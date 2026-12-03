#include <Arduino.h>
#include <FS.h>
#include <WiFi.h>

#include "commstructs.h"
#include "newproto.h"
#include "storage.h"
#include "tag_db.h"
#include "web.h"

#ifdef HAS_TFT

#include "ips_display.h"

#define YELLOW_SENSE 8  // sense AP hardware

#ifdef HAS_ELECROW_ADV_2_8
#define TFT_BACKLIGHT 38
#else
#define TFT_BACKLIGHT 14
#endif

TFT_eSPI tft2 = TFT_eSPI();
uint8_t YellowSense = 0;
bool tftLogscreen = true;
bool tftOverride = false;

static SemaphoreHandle_t tftMutex = xSemaphoreCreateRecursiveMutex();

TFTLock::TFTLock() {
    xSemaphoreTakeRecursive(tftMutex, portMAX_DELAY);
}

TFTLock::~TFTLock() {
    xSemaphoreGiveRecursive(tftMutex);
}

#if defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL

#if defined HAS_LILYGO_TPANEL
static const uint8_t st7701_type9_init_operations_lilygo[] = {

    BEGIN_WRITE,
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x13,

    WRITE_C8_D8, 0xEF, 0x08,

    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x10,

    WRITE_C8_D16, 0xC0, 0x3B, 0x00,
    WRITE_C8_D16, 0xC1, 0x0B, 0x02,

    WRITE_COMMAND_8, 0xC2,
    WRITE_BYTES, 3, 0x30, 0x02, 0x37,

    WRITE_C8_D8, 0xCC, 0x10,

    WRITE_COMMAND_8, 0xB0,  // Positive Voltage Gamma Control
    WRITE_BYTES, 16,
    0x00, 0x0F, 0x16, 0x0E,
    0x11, 0x07, 0x09, 0x09,
    0x08, 0x23, 0x05, 0x11,
    0x0F, 0x28, 0x2D, 0x18,

    WRITE_COMMAND_8, 0xB1,  // Negative Voltage Gamma Control
    WRITE_BYTES, 16,
    0x00, 0x0F, 0x16, 0x0E,
    0x11, 0x07, 0x09, 0x08,
    0x09, 0x23, 0x05, 0x11,
    0x0F, 0x28, 0x2D, 0x18,

    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x11,

    WRITE_C8_D8, 0xB0, 0x4D,
    WRITE_C8_D8, 0xB1, 0x33,
    WRITE_C8_D8, 0xB2, 0x87,
    WRITE_C8_D8, 0xB5, 0x4B,
    WRITE_C8_D8, 0xB7, 0x8C,
    WRITE_C8_D8, 0xB8, 0x20,
    WRITE_C8_D8, 0xC1, 0x78,
    WRITE_C8_D8, 0xC2, 0x78,
    WRITE_C8_D8, 0xD0, 0x88,

    WRITE_COMMAND_8, 0xE0,
    WRITE_BYTES, 3, 0x00, 0x00, 0x02,

    WRITE_COMMAND_8, 0xE1,
    WRITE_BYTES, 11,
    0x02, 0xF0, 0x00, 0x00,
    0x03, 0xF0, 0x00, 0x00,
    0x00, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE2,
    WRITE_BYTES, 12,
    0x10, 0x10, 0x40, 0x40,
    0xF2, 0xF0, 0x00, 0x00,
    0xF2, 0xF0, 0x00, 0x00,

    WRITE_COMMAND_8, 0xE3,
    WRITE_BYTES, 4, 0x00, 0x00, 0x11, 0x11,

    WRITE_C8_D16, 0xE4, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE5,
    WRITE_BYTES, 16,
    0x07, 0xEF, 0xF0, 0xF0,
    0x09, 0xF1, 0xF0, 0xF0,
    0x03, 0xF3, 0xF0, 0xF0,
    0x05, 0xED, 0xF0, 0xF0,

    WRITE_COMMAND_8, 0xE6,
    WRITE_BYTES, 4, 0x00, 0x00, 0x11, 0x11,

    WRITE_C8_D16, 0xE7, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE8,
    WRITE_BYTES, 16,
    0x08, 0xF0, 0xF0, 0xF0,
    0x0A, 0xF2, 0xF0, 0xF0,
    0x04, 0xF4, 0xF0, 0xF0,
    0x06, 0xEE, 0xF0, 0xF0,

    WRITE_COMMAND_8, 0xEB,
    WRITE_BYTES, 7,
    0x00, 0x00, 0xE4, 0xE4,
    0x44, 0x88, 0x40,

    WRITE_C8_D16, 0xEC, 0x78, 0x00,

    WRITE_COMMAND_8, 0xED,
    WRITE_BYTES, 16,
    0x20, 0xF9, 0x87, 0x76,
    0x65, 0x54, 0x4F, 0xFF,
    0xFF, 0xF4, 0x45, 0x56,
    0x67, 0x78, 0x9F, 0x02,

    WRITE_COMMAND_8, 0xEF,
    WRITE_BYTES, 6,
    0x10, 0x0D, 0x04, 0x08,
    0x3F, 0x1F,

    // WRITE_C8_D8, 0xCD, 0x05,//Test

    WRITE_C8_D8, 0x3A, 0x55,

    WRITE_C8_D8, 0x36, 0x08,

    WRITE_COMMAND_8, 0x11,

    // WRITE_COMMAND_8, 0xFF,//Test
    // WRITE_BYTES, 5,
    // 0x77, 0x01, 0x00, 0x00,
    // 0x12,

    // WRITE_C8_D8, 0xD1, 0x81,//Test
    // WRITE_C8_D8, 0xD2, 0x08,//Test

    WRITE_COMMAND_8, 0x29,  // Display On

    // WRITE_C8_D8, 0x35, 0x00,//Test
    // WRITE_C8_D8, 0xCE, 0x04,//Test

    // WRITE_COMMAND_8, 0xF2,//Test
    // WRITE_BYTES, 4,
    // 0xF0, 0xA3, 0xA3, 0x71,

    END_WRITE};
Arduino_DataBus* bus = new Arduino_XL9535SWSPI(IIC_SDA /* SDA */, IIC_SCL /* SCL */, -1 /* XL PWD */,
                                               XL95X5_CS /* XL CS */, XL95X5_SCLK /* XL SCK */, XL95X5_MOSI /* XL MOSI */);
Arduino_ESP32RGBPanel* rgbpanel = new Arduino_ESP32RGBPanel(
    -1 /* DE */, LCD_VSYNC /* VSYNC */, LCD_HSYNC /* HSYNC */, LCD_PCLK /* PCLK */,
    LCD_B0 /* B0 */, LCD_B1 /* B1 */, LCD_B2 /* B2 */, LCD_B3 /* B3 */, LCD_B4 /* B4 */,
    LCD_G0 /* G0 */, LCD_G1 /* G1 */, LCD_G2 /* G2 */, LCD_G3 /* G3 */, LCD_G4 /* G4 */, LCD_G5 /* G5 */,
    LCD_R0 /* R0 */, LCD_R1 /* R1 */, LCD_R2 /* R2 */, LCD_R3 /* R3 */, LCD_R4 /* R4 */,
    1 /* hsync_polarity */, 20 /* hsync_front_porch */, 2 /* hsync_pulse_width */, 0 /* hsync_back_porch */,
    1 /* vsync_polarity */, 30 /* vsync_front_porch */, 8 /* vsync_pulse_width */, 1 /* vsync_back_porch */,
    10 /* pclk_active_neg */, 6000000L /* prefer_speed */, true /* useBigEndian */,
    0 /* de_idle_high*/, 0 /* pclk_idle_high */);
Arduino_RGB_Display* gfx = new Arduino_RGB_Display(
    LCD_WIDTH /* width */, LCD_HEIGHT /* height */, rgbpanel, 0 /* rotation */, true /* auto_flush */,
    bus, -1 /* RST */, st7701_type9_init_operations_lilygo, sizeof(st7701_type9_init_operations_lilygo));

#else
static const uint8_t st7701_4848S040_init[] = {
    BEGIN_WRITE,
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x10,

    WRITE_C8_D16, 0xC0, 0x3B, 0x00,
    WRITE_C8_D16, 0xC1, 0x0D, 0x02,
    WRITE_C8_D16, 0xC2, 0x31, 0x05,
    WRITE_C8_D8, 0xCD, 0x00,  // 0xCD, 0x08 !!

    WRITE_COMMAND_8, 0xB0,  // Positive Voltage Gamma Control
    WRITE_BYTES, 16,
    0x00, 0x11, 0x18, 0x0E, 0x11, 0x06, 0x07, 0x08,
    0x07, 0x22, 0x04, 0x12, 0x0F, 0xAA, 0x31, 0x18,

    WRITE_COMMAND_8, 0xB1,  // Negative Voltage Gamma Control
    WRITE_BYTES, 16,
    0x00, 0x11, 0x19, 0x0E, 0x12, 0x07, 0x08, 0x08,
    0x08, 0x22, 0x04, 0x11, 0x11, 0xA9, 0x32, 0x18,

    // PAGE1
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x11,

    WRITE_C8_D8, 0xB0, 0x60,  // Vop=4.7375v
    WRITE_C8_D8, 0xB1, 0x32,  // VCOM=32
    WRITE_C8_D8, 0xB2, 0x07,  // VGH=15v
    WRITE_C8_D8, 0xB3, 0x80,
    WRITE_C8_D8, 0xB5, 0x49,  // VGL=-10.17v
    WRITE_C8_D8, 0xB7, 0x85,
    WRITE_C8_D8, 0xB8, 0x21,  // AVDD=6.6 & AVCL=-4.6
    WRITE_C8_D8, 0xC1, 0x78,
    WRITE_C8_D8, 0xC2, 0x78,

    WRITE_COMMAND_8, 0xE0,
    WRITE_BYTES, 3, 0x00, 0x1B, 0x02,

    WRITE_COMMAND_8, 0xE1,
    WRITE_BYTES, 11,
    0x08, 0xA0, 0x00, 0x00,
    0x07, 0xA0, 0x00, 0x00,
    0x00, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE2,
    WRITE_BYTES, 12,
    0x11, 0x11, 0x44, 0x44,
    0xED, 0xA0, 0x00, 0x00,
    0xEC, 0xA0, 0x00, 0x00,

    WRITE_COMMAND_8, 0xE3,
    WRITE_BYTES, 4, 0x00, 0x00, 0x11, 0x11,

    WRITE_C8_D16, 0xE4, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE5,
    WRITE_BYTES, 16,
    0x0A, 0xE9, 0xD8, 0xA0, 0x0C, 0xEB, 0xD8, 0xA0,
    0x0E, 0xED, 0xD8, 0xA0, 0x10, 0xEF, 0xD8, 0xA0,

    WRITE_COMMAND_8, 0xE6,
    WRITE_BYTES, 4, 0x00, 0x00, 0x11, 0x11,

    WRITE_C8_D16, 0xE7, 0x44, 0x44,

    WRITE_COMMAND_8, 0xE8,
    WRITE_BYTES, 16,
    0x09, 0xE8, 0xD8, 0xA0,
    0x0B, 0xEA, 0xD8, 0xA0,
    0x0D, 0xEC, 0xD8, 0xA0,
    0x0F, 0xEE, 0xD8, 0xA0,

    WRITE_COMMAND_8, 0xEB,
    WRITE_BYTES, 7, 0x02, 0x00, 0xE4, 0xE4, 0x88, 0x00, 0x40,

    WRITE_C8_D16, 0xEC, 0x3C, 0x00,

    WRITE_COMMAND_8, 0xED,
    WRITE_BYTES, 16,
    0xAB, 0x89, 0x76, 0x54, 0x02, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0x20, 0x45, 0x67, 0x98, 0xBA,

    //-----------VAP & VAN---------------
    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x13,

    WRITE_C8_D8, 0xE5, 0xE4,

    WRITE_COMMAND_8, 0xFF,
    WRITE_BYTES, 5, 0x77, 0x01, 0x00, 0x00, 0x00,

    // WRITE_COMMAND_8, 0x21,   // 0x20 normal, 0x21 IPS !!
    WRITE_C8_D8, 0x3A, 0x50,  // 0x70 RGB888, 0x60 RGB666, 0x50 RGB565
    WRITE_COMMAND_8, 0x11,    // Sleep Out
    END_WRITE,

    DELAY, 120,

    BEGIN_WRITE,
    WRITE_COMMAND_8, 0x29,  // Display On
    END_WRITE};
Arduino_DataBus* bus = new Arduino_SWSPI(
    GFX_NOT_DEFINED /* DC */, SPI_LCD_CS /* CS */, SPI_LCD_SCLK /* SCK */, SPI_LCD_MOSI /* MOSI */, GFX_NOT_DEFINED /* MISO */);
Arduino_ESP32RGBPanel* rgbpanel = new Arduino_ESP32RGBPanel(
    LCD_DE /* DE */, LCD_VSYNC /* VSYNC */, LCD_HSYNC /* HSYNC */, LCD_PCLK /* PCLK */,
    LCD_R0 /* B0 */, LCD_R1 /* B1 */, LCD_R2 /* B2 */, LCD_R3 /* B3 */, LCD_R4 /* B4 */,
    LCD_G0 /* G0 */, LCD_G1 /* G1 */, LCD_G2 /* G2 */, LCD_G3 /* G3 */, LCD_G4 /* G4 */, LCD_G5 /* G5 */,
    LCD_B0 /* R0 */, LCD_B1 /* R1 */, LCD_B2 /* R2 */, LCD_B3 /* R3 */, LCD_B4 /* R4 */,
    1 /* hsync_polarity */, 10 /* hsync_front_porch */, 8 /* hsync_pulse_width */, 50 /* hsync_back_porch */,
    1 /* vsync_polarity */, 10 /* vsync_front_porch */, 8 /* vsync_pulse_width */, 20 /* vsync_back_porch */,
    10 /* pclk_active_neg */, 6000000L /* prefer_speed */, true);
Arduino_RGB_Display* gfx = new Arduino_RGB_Display(
    LCD_WIDTH /* width */, LCD_HEIGHT /* height */, rgbpanel, 0 /* rotation */, true /* auto_flush */,
    bus, -1 /* RST */, st7701_4848S040_init, sizeof(st7701_4848S040_init));

#endif
#endif

#if defined HAS_GT911_TOUCH || defined HAS_CST3240_TOUCH
#include <Wire.h>

#define TOUCH_MAX_POINTS 5
static_assert(LCD_WIDTH == LCD_HEIGHT, "touch rotation assumes a square panel");

/// @brief Reads the touch controller. Fills up to TOUCH_MAX_POINTS points in panel coordinates.
/// @return the number of points touching the panel, 0 when nothing touches it
static uint8_t touch_read(uint16_t* xs, uint16_t* ys, uint8_t* ids, uint8_t* sizes);

#if defined HAS_GT911_TOUCH
#include <Touch_GT911.h>
#define TOUCH_GT911_SCL 45
#define TOUCH_GT911_SDA 19
Touch_GT911 ts = Touch_GT911(TOUCH_GT911_SDA, TOUCH_GT911_SCL, max(480, 0), max(480, 0));

void touch_init() {
    ts.begin();
}

static uint8_t touch_read(uint16_t* xs, uint16_t* ys, uint8_t* ids, uint8_t* sizes) {
    ts.read();
    if (!ts.isTouched) return 0;
    uint8_t count = ts.touches;
    if (count > TOUCH_MAX_POINTS) count = TOUCH_MAX_POINTS;  // the GT911 tracks at most 5 points
    for (uint8_t i = 0; i < count; i++) {
        xs[i] = map(ts.points[i].x, 480, 0, 0, 480 - 1);
        ys[i] = map(ts.points[i].y, 480, 0, 0, 480 - 1);
        ids[i] = ts.points[i].id;
        sizes[i] = ts.points[i].size;
    }
    return count;
}

#else  // HAS_CST3240_TOUCH: Hynitron CST3240 of the LilyGO T-Panel S3

/* The CST3240 shares the I2C bus with the XL9535 port expander, which also
   holds its reset line. Touch data is a 27 byte block at register 0xD000:
   byte 5 holds the number of fingers, finger 0 sits at offset 0 and finger
   n > 0 at 2 + 5n, each as [id<<4 | state, x>>4, y>>4, x&15<<4 | y&15, pressure].
   Writing 0xAB to 0xD000 afterwards tells the chip the data has been read. */
#define CST3240_REG_TOUCH_H 0xD0
#define CST3240_REG_TOUCH_L 0x00
#define CST3240_DATA_LEN 27
#define CST3240_SYNC 0xAB

static bool cst3240_found = false;

void touch_init() {
    Arduino_XL9535SWSPI* expander = static_cast<Arduino_XL9535SWSPI*>(bus);
    expander->pinMode(XL95X5_TOUCH_RST, OUTPUT);
    expander->digitalWrite(XL95X5_TOUCH_RST, LOW);
    delay(20);
    expander->digitalWrite(XL95X5_TOUCH_RST, HIGH);
    delay(100);
    Wire.beginTransmission(CST3240_ADDRESS);
    cst3240_found = (Wire.endTransmission() == 0);
    Serial.printf("CST3240 touch controller %s\r\n", cst3240_found ? "found" : "not found");
}

static uint8_t touch_read(uint16_t* xs, uint16_t* ys, uint8_t* ids, uint8_t* sizes) {
    if (!cst3240_found) return 0;
    uint8_t raw[CST3240_DATA_LEN];
    Wire.beginTransmission(CST3240_ADDRESS);
    Wire.write(CST3240_REG_TOUCH_H);
    Wire.write(CST3240_REG_TOUCH_L);
    if (Wire.endTransmission(false) != 0) return 0;
    if (Wire.requestFrom((uint8_t)CST3240_ADDRESS, (uint8_t)CST3240_DATA_LEN) != CST3240_DATA_LEN) return 0;
    Wire.readBytes(raw, CST3240_DATA_LEN);
    Wire.beginTransmission(CST3240_ADDRESS);
    Wire.write(CST3240_REG_TOUCH_H);
    Wire.write(CST3240_REG_TOUCH_L);
    Wire.write(CST3240_SYNC);
    Wire.endTransmission();

    uint8_t count = raw[5] & 0x0F;
    if (count > TOUCH_MAX_POINTS) count = TOUCH_MAX_POINTS;
    for (uint8_t i = 0; i < count; i++) {
        const uint8_t* p = &raw[i == 0 ? 0 : 2 + 5 * i];
        uint16_t x = (p[1] << 4) | (p[3] >> 4);
        uint16_t y = (p[2] << 4) | (p[3] & 0x0F);
        xs[i] = x < LCD_WIDTH ? x : LCD_WIDTH - 1;
        ys[i] = y < LCD_HEIGHT ? y : LCD_HEIGHT - 1;
        ids[i] = p[0] >> 4;
        sizes[i] = p[4];
    }
    return count;
}
#endif

/// @brief Turns panel coordinates into coordinates of the rotated picture, matching Arduino_RGB_Display's rotation
static void touch_rotate(uint16_t& x, uint16_t& y) {
    const uint16_t max = LCD_WIDTH - 1;
    const uint16_t px = x, py = y;
    switch (config.tftrotation & 3) {
        case 1:
            x = py;
            y = max - px;
            break;
        case 2:
            x = max - px;
            y = max - py;
            break;
        case 3:
            x = max - py;
            y = px;
            break;
    }
}

/// @brief The zone (0 = top left, counting left to right, then top to bottom) a point falls in
static uint8_t touch_zone(uint16_t x, uint16_t y) {
    uint8_t cols = 2, rows = 1;
    switch (config.touchzones) {
        case 4:
            rows = 2;
            break;
        case 6:
            rows = 3;
            break;
        case 9:
            cols = 3;
            rows = 3;
            break;
        case 10:
            rows = 5;
            break;
    }
    uint8_t col = (uint32_t)x * cols / LCD_WIDTH;
    uint8_t row = (uint32_t)y * rows / LCD_HEIGHT;
    if (col >= cols) col = cols - 1;
    if (row >= rows) row = rows - 1;
    return row * cols + col;
}

static uint32_t last_touch_read = 0;
static bool touch_down = false;

void touch_loop() {
    if (millis() - last_touch_read < 50) return;
    last_touch_read = millis();

    uint16_t xs[TOUCH_MAX_POINTS], ys[TOUCH_MAX_POINTS];
    uint8_t ids[TOUCH_MAX_POINTS], sizes[TOUCH_MAX_POINTS];
    uint8_t count = touch_read(xs, ys, ids, sizes);
    if (count > 0) {
        for (uint8_t i = 0; i < count; i++) touch_rotate(xs[i], ys[i]);
        // Stream the real touch positions (also while dragging) over websocket
        wsSendTouch(count, xs, ys, ids, sizes);
        if (!touch_down) {
            touch_down = true;
            // a new touch is a button press of the display's tag: Home Assistant offers BUTTON1..BUTTON10 as triggers
            uint8_t zone = touch_zone(xs[0], ys[0]);
            Serial.printf("Touch position X: %u Y: %u zone %u\r\n", xs[0], ys[0], zone + 1);
            sendAvail(WAKEUP_REASON_BUTTON1 + zone);
            /* A touch is a single event. sendAvail() has already broadcast it; clear it now,
               or every later status message of this tag (e.g. when the picture that answers
               the touch arrives a second later) reports the button again, and Home Assistant
               fires it a second time - a toggle then switches straight back. */
            uint8_t mac[8];
            WiFi.macAddress(mac);
            memset(&mac[6], 0, 2);
            TagDBLock lock;
            tagRecord* tag = tagRecord::findByMAC(mac);
            if (tag != nullptr) tag->wakeupReason = 0;
        }
    } else if (touch_down) {
        touch_down = false;
        wsSendTouch(0, nullptr, nullptr, nullptr, nullptr);  // fingers just left the panel, send one release event
    }
}
#else
void touch_init() {
}
void touch_loop() {
}
#endif

void TFTLog(String text) {
    TFTLock lock;
#if defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL

    gfx->setTextSize(2);

    if (tftLogscreen == false) {
        gfx->fillScreen(BLACK);
        gfx->setCursor(0, 0);
        tftLogscreen = true;
    }
    if (text.isEmpty()) return;
    gfx->setTextColor(WHITE);
    gfx->println(text);

#else

    if (tftLogscreen == false) {
        tft2.fillScreen(TFT_BLACK);
        tft2.setCursor(0, 0, (tft2.width() == 160 ? 1 : 2));
        tftLogscreen = true;
    } else {
        if (tft2.width() == 160) tft2.setCursor(0, tft2.getCursorY(), 1);
    }
    if (text.isEmpty()) return;
    tft2.setTextColor(TFT_SILVER);
    if (text.startsWith("!")) {
        tft2.setTextColor(TFT_RED);
        text = text.substring(1);
    } else if (text.indexOf("http") != -1) {
        int httpIndex = text.indexOf("http");
        tft2.print(text.substring(0, httpIndex));
        tft2.setTextColor(TFT_YELLOW);
        if (tft2.width() == 160) {
            tft2.setCursor(0, tft2.getCursorY() + 8, 2);
            text = text.substring(httpIndex + 7);
        } else {
            text = text.substring(httpIndex);
        }
    } else if (text.indexOf(":") != -1) {
        int colonIndex = text.indexOf(":");
        tft2.setTextColor(TFT_SILVER);
        tft2.print(text.substring(0, colonIndex + 1));
        tft2.setTextColor(TFT_WHITE);
        if (tft2.width() == 160) tft2.setCursor(0, tft2.getCursorY() + 8, 2);
        text = text.substring(colonIndex + 1);
    } else if (text.endsWith("!")) {
        tft2.setTextColor(TFT_GREEN);
    }
    tft2.println(text);
#endif
}

int32_t findId(uint8_t mac[8]) {
    TagDBLock lock;
    for (uint32_t c = 0; c < tagDB.size(); c++) {
        tagRecord* tag = tagDB.at(c);
        if (memcmp(tag->mac, mac, 8) == 0 && tag->version == 0) {
            return c;
        }
    }
    return -1;
}

void sendAvail(uint8_t wakeupReason) {
    struct espAvailDataReq eadr = {0};
    uint8_t mac[6];
    WiFi.macAddress(mac);
    memcpy(&eadr.src, mac, 6);
    eadr.adr.lastPacketRSSI = WiFi.RSSI();
    eadr.adr.currentChannel = config.channel;
#ifdef TFT_HW_TYPE
    eadr.adr.hwType = TFT_HW_TYPE;
#elif defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL
    eadr.adr.hwType = 0xE2;
#else
    eadr.adr.hwType = (tft2.width() == 160 ? 0xE1 : 0xE0);
#endif
    eadr.adr.wakeupReason = wakeupReason;
    eadr.adr.capabilities = 0;
    eadr.adr.tagSoftwareVersion = 0;
    eadr.adr.customMode = 0;
    processDataReq(&eadr, true);
}

void yellow_ap_display_init(void) {
    TFTLock lock;
#if defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL

    tftLogscreen = true;

    pinMode(LCD_BL, OUTPUT);
    digitalWrite(LCD_BL, HIGH);

#if ESP_ARDUINO_VERSION_MAJOR == 2
    ledcAttachPin(LCD_BL, 1);
    ledcSetup(1, 1000, 8);
    ledcWrite(1, config.tft);  // brightness
#else
    ledcAttachChannel(LCD_BL, 1000, 8, 1);
    ledcWriteChannel(1, config.tft);
#endif

#if defined HAS_LILYGO_TPANEL
    Wire.begin(IIC_SDA, IIC_SCL);
#endif
    gfx->begin();
    gfx->fillScreen(BLACK);

#else
#ifdef HAS_ELECROW_C6
    YellowSense = 0;
#else
    pinMode(YELLOW_SENSE, INPUT_PULLDOWN);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    if (digitalRead(YELLOW_SENSE) == HIGH) YellowSense = 1;
#endif
    pinMode(TFT_BACKLIGHT, OUTPUT);
    digitalWrite(TFT_BACKLIGHT, LOW);

    tft2.init();
#ifdef ST7735_NANO_TLSR
    YellowSense = 0;
    tft2.setRotation(1);
#else
    tft2.setRotation(YellowSense == 1 ? 1 : 3);
#endif
    tft2.fillScreen(TFT_BLACK);
    tft2.setCursor(12, 0, (tft2.width() == 160 ? 1 : 2));
    tft2.setTextColor(TFT_WHITE);
    tftLogscreen = true;

#if ESP_ARDUINO_VERSION_MAJOR == 2
    ledcSetup(1, 5000, 8);
    ledcAttachPin(TFT_BACKLIGHT, 1);
    ledcWrite(1, config.tft);
    if (tft2.width() == 160) {
        GPIO.func_out_sel_cfg[TFT_BACKLIGHT].inv_sel = 1;
    }
#else
    ledcAttachChannel(TFT_BACKLIGHT, 5000, 8, 1);
    ledcWriteChannel(1, config.tft);
    if (tft2.width() == 160) ledcOutputInvert(TFT_BACKLIGHT, true);
#endif
#endif
    touch_init();
}

// Runs in its own FreeRTOS task so periodic checkin and touch input keep
// working even when the main loop is blocked for a long time (content
// generation does synchronous HTTP requests with multi-second timeouts, which
// stall loop() and with it the checkin and touch polling).
// It only does work that is safe off the main loop: reading touch (I2C +
// wsSendTouch, which is mutex-protected) and the checkin sendAvail(). It must
// NOT draw to the display, because gfx/tft2 are also driven from other contexts
// (content generation in makeimage, the web flasher task) and share the bus.
void yellow_ap_touch_task(void* parameter) {
    bool first_run = false;
    uint32_t last_checkin = 0;
    while (1) {
        if (!first_run) {
            sendAvail(0xFC);
            first_run = true;
        }
        if (millis() - last_checkin >= 60000) {
            sendAvail(0);
            last_checkin = millis();
            tftLogscreen = false;
        }
        touch_loop();
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

#if defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL
/// @brief Draws a full screen RGB565 picture. Hold TFTLock while calling.
static void drawPanelImage(fs::File& file) {
    /* The RGB panel is driven by Arduino_GFX (gfx), not by tft2: the
       TFT_eSPI driver defines (ILI9341) force tft2 to 240x320, so a
       sprite sized from tft2 read only part of the image and drew it
       with the wrong row length. Use the panel's own size. */
    long dx = gfx->width();
    long dy = gfx->height();
    size_t bytes = (size_t)dx * dy * 2;
    uint16_t* buf = (uint16_t*)ps_malloc(bytes);
    if (buf) {
        file.readBytes((char*)buf, bytes);
        gfx->draw16bitRGBBitmap(0, 0, buf, dx, dy);
        free(buf);
    }
    tftLogscreen = false;
}
#endif

void tftApplyRotation(bool redraw) {
#if defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL
    TFTLock lock;
    gfx->setRotation(config.tftrotation & 3);
    gfx->fillScreen(BLACK);
    gfx->setCursor(0, 0);
    tftLogscreen = true;
    if (!redraw) return;

    /* show the picture the display had again, now rotated. A received picture is kept
       while previews are on; content the AP renders itself goes straight to the display
       and is not kept, so that is rendered again instead. */
    uint8_t mac[8];
    WiFi.macAddress(mac);
    memset(&mac[6], 0, 2);
    char path[40];
    snprintf(path, sizeof(path), "/current/%02X%02X%02X%02X%02X%02X%02X%02X.raw",
             mac[7], mac[6], mac[5], mac[4], mac[3], mac[2], mac[1], mac[0]);
    fs::File file = contentFS->open(path);
    if (file) {
        drawPanelImage(file);
        file.close();
        return;
    }
    tagRecord* tag = tagRecord::findByMAC(mac);
    if (tag != nullptr) tag->nextupdate = 0;
#endif
}

void yellow_ap_display_loop(void) {
    static time_t last_update = 0;

    if (millis() - last_update >= 3000) {
        uint8_t wifimac[8];
        WiFi.macAddress(wifimac);
        memset(&wifimac[6], 0, 2);
        tagRecord* tag = tagRecord::findByMAC(wifimac);
        if (tag == nullptr) {
            last_update = millis();
            return;
        }
        if (tag->pendingCount > 0 && tftOverride == false) {
            String filename = tag->filename;
            fs::File file = contentFS->open(filename);
            if (!file) {
                Serial.print("No current file. Canceling request\r\n");
                prepareCancelPending(tag->mac);
                return;
            }

            {
                TFTLock lock;
#if defined HAS_LILYGO_TPANEL || defined HAS_4inch_TPANEL
                drawPanelImage(file);
                file.close();
#else
                TFT_eSprite spr = TFT_eSprite(&tft2);
                spr.setColorDepth(16);
                if (tag->len == tft2.width() * tft2.height()) spr.setColorDepth(8);
                spr.createSprite(tft2.width(), tft2.height());
                void* spriteData = spr.getPointer();
                size_t bytesRead = file.readBytes((char*)spriteData, spr.width() * spr.height() * 2);
                file.close();
                spr.pushSprite(0, 0);
#endif

                tftLogscreen = false;
            }

            struct espXferComplete xfc = {0};
            memcpy(xfc.src, tag->mac, 8);
            processXferComplete(&xfc, true);
        }
        last_update = millis();
    }
}

#endif