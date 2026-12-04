#include "SPIFFSEditor.h"

#include <FS.h>

#include "system.h"
#include "tag_db.h"
#include "uploadinfo.h"

#define SPIFFS_MAXLENGTH_FILEPATH 32

SPIFFSEditor::SPIFFSEditor(const fs::FS &fs, const String &username, const String &password)
    : _fs(fs), _username(username), _password(password) {
}

bool SPIFFSEditor::canHandle(AsyncWebServerRequest *request) const {
    if (request->url().equalsIgnoreCase("/edit")) {
        if (request->method() == HTTP_GET) {
            if (request->hasParam("list")) {
                return true;
            }
            if (request->hasParam("edit")) {
                request->_tempFile = _fs.open("/" + request->arg("edit"), "r");
                if (!request->_tempFile) {
                    return false;
                }
                if (request->_tempFile.isDirectory()) {
                    request->_tempFile.close();
                    return false;
                }
            }
            if (request->hasParam("download")) {
                request->_tempFile = _fs.open("/" + request->arg("download"), "r");
                if (!request->_tempFile) {
                    return false;
                }
                if (request->_tempFile.isDirectory()) {
                    request->_tempFile.close();
                    return false;
                }
            }
            return true;
        } else if (request->method() == HTTP_POST || request->method() == HTTP_DELETE || request->method() == HTTP_PUT) {
            return true;
        }
    }
    return false;
}

String SPIFFSEditor::listFilesRecursively(String path, bool recursive, bool withSize) {
    if (recursive && (path == "//www" || path == "//tagtypes" || path == "//current" || path == "//fonts" || path == "//temp" || path == "//odcfg")) return "";

    File dir = _fs.open(path);
    String output = "";

    if (!withSize) {
        // readdir only: openNextFile() stats and opens every file, which takes ~80 ms per file on LittleFS
        bool isDir = false;
        String entry = dir.getNextFileName(&isDir);
        while (entry.length()) {
            const String name = entry.substring(entry.lastIndexOf('/') + 1);
            if (isDir) {
                if (recursive) {
                    output += listFilesRecursively(String(path + "/" + name), true, false);
                } else {
                    output += ",{\"type\":\"dir\",\"name\":\"" + name + "\"}";
                }
            } else if (recursive) {
                output += ",{\"type\":\"file\",\"name\":\"" + path.substring(2) + "/" + name + "\"}";
            } else {
                output += ",{\"type\":\"file\",\"name\":\"" + name + "\"}";
            }
            vTaskDelay(1);  // a long listing must not starve the idle task (task watchdog)
            entry = dir.getNextFileName(&isDir);
        }
        dir.close();
        return output;
    }

    File file = dir.openNextFile();
    bool isFirstFile = true;

    while (file) {
        if (file.isDirectory()) {
            if (recursive) {
                String subDirPath = String(path + "/" + file.name());
                String subDirOutput = listFilesRecursively(subDirPath, true, true);
                output += subDirOutput;
            } else {
                output += ",{\"type\":\"dir\",\"name\":\"" + String(file.name()) + "\"}";
            }
        } else {
            if (recursive) {
                output += ",{\"type\":\"file\",\"name\":\"" + path.substring(2) + "/" + String(file.name()) + "\",\"size\":" + file.size() + "}";
            } else {
                output += ",{\"type\":\"file\",\"name\":\"" + String(file.name()) + "\",\"size\":" + file.size() + "}";
            }
        }
        vTaskDelay(1);  // a long listing must not starve the idle task (task watchdog)
        file = dir.openNextFile();
    }
    dir.close();
    return output;
}

void SPIFFSEditor::handleRequest(AsyncWebServerRequest *request) {
    if (_username.length() && _password.length() && !request->authenticate(_username.c_str(), _password.c_str())) {
        return request->requestAuthentication();
    }

    if (request->method() == HTTP_GET) {
        if (request->hasParam("list")) {
            const String path = request->getParam("list")->value();
            // nosize: names only, much faster
            String output = "[" + listFilesRecursively(path, request->hasParam("recursive"), !request->hasParam("nosize")).substring(1) + "]";
            request->send(200, "application/json", output);
        } else if (request->hasParam("edit") || request->hasParam("download")) {
            request->send(request->_tempFile, request->_tempFile.name(), String(), request->hasParam("download"));
        } else {
            const char *buildTime = __DATE__ " " __TIME__ " GMT";
            if (request->header("If-Modified-Since").equals(buildTime)) {
                request->send(304);
            } else {
                AsyncWebServerResponse *response = request->beginResponse(_fs, "/www/edit.html", "text/html");
                response->addHeader("Last-Modified", buildTime);
                request->send(response);
            }
        }
    } else if (request->method() == HTTP_DELETE) {
        if (request->hasParam("path", true)) {
            _fs.remove("/" + request->getParam("path", true)->value());
            request->send(200, "", "DELETE: " + request->getParam("path", true)->value());
        } else {
            request->send(404);
        }
    } else if (request->method() == HTTP_POST) {
        if (request->getResponse()) return;  // the upload handler already answered with an error
        if (request->hasParam("data", true, true)) {
            request->send(200, "", "UPLOADED: " + request->getParam("data", true, true)->value());
        } else {
            request->send(500);
        }
    } else if (request->method() == HTTP_PUT) {
        if (request->hasParam("path", true)) {
            String filename = request->getParam("path", true)->value();
            if (_fs.exists(filename)) {
                request->send(200);
            } else {
                if (filename.c_str()[0] != '/') {
                    filename = "/" + filename;
                }
                fs::File f = _fs.open(filename, "w");
                if (f) {
                    f.write((uint8_t)0x00);
                    f.close();
                    request->send(200, "", "CREATE: " + filename);
                } else {
                    request->send(500);
                }
            }
        } else {
            request->send(400);
        }
    }
}

// Same upload path as /littlefs_put (uploadinfo.h): checks the free space, writes in 32 KB blocks under fsMutex
// and removes the partial file when the client disconnects. Writing through an open File here hit a LittleFS
// assert ("file not open") on large uploads.
void SPIFFSEditor::handleUpload(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    if (!index) {
        if (_username.length() && !request->authenticate(_username.c_str(), _password.c_str())) {
            request->send(401);
            return;
        }
        const String path = filename.c_str()[0] == '/' ? filename : "/" + filename;
        const int lastSlash = path.lastIndexOf('/');
        if (lastSlash > 0) {
            const String folderPath = path.substring(0, lastSlash);
            xSemaphoreTake(fsMutex, portMAX_DELAY);
            if (!_fs.exists(folderPath)) _fs.mkdir(folderPath);
            xSemaphoreGive(fsMutex);
        }
        if (beginUpload(request, path) == nullptr) return;
    }

    UploadInfo *uploadInfo = static_cast<UploadInfo *>(request->_tempObject);
    if (uploadInfo == nullptr) return;

    if (len) appendUploadInfo(uploadInfo, data, len);
    if (!final) return;

    flushUploadInfo(uploadInfo);
    const bool error = uploadInfo->error;
    if (error) logLine("Failed to write " + String(uploadInfo->filename));
    // a new tagtype definition replaces the one getHwType() has cached, as in /littlefs_put:
    // without this the AP keeps drawing in the old size while the web UI already reads the new one
    if (!error && strncmp(uploadInfo->filename, "/tagtypes/", 10) == 0) forgetHwType(strtol(uploadInfo->filename + 10, nullptr, 16));
    request->_tempObject = nullptr;
    free(uploadInfo);
    if (error) request->send(507, "text/plain", "Error. Disk full?");
}
