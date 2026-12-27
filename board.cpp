#include "board.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <esp_heap_caps.h>

namespace Board {
namespace {
constexpr int Width = 480, Height = 272;
constexpr int Backlight = 1;
Arduino_ESP32QSPI bus(45 /* CS */, 47 /* SCK */, 21, 48, 40, 39 /* D0..D3 */);
Arduino_NV3041A lcd(&bus, GFX_NOT_DEFINED, 0 /* landscape */, true /* IPS */);
uint16_t* frame = nullptr;

constexpr int TouchSda = 8, TouchScl = 4, TouchInt = 3, TouchReset = 38;
constexpr uint16_t ProductId = 0x8140, PointInfo = 0x814e;
uint8_t address = 0;

void selectRegister(uint16_t reg) {
    Wire.beginTransmission(address);
    Wire.write(highByte(reg));
    Wire.write(lowByte(reg));
}

bool readRegister(uint16_t reg, uint8_t* dst, size_t size) {
    selectRegister(reg);
    if (Wire.endTransmission(false) || Wire.requestFrom(address, size) != size)
        return false;
    for (size_t i = 0; i < size; ++i) dst[i] = Wire.read();
    return true;
}

bool probeTouch() {
    uint8_t id[3];
    return address && readRegister(ProductId, id, sizeof id) &&
           id[0] == '9' && id[1] == '1' && id[2] == '1';
}

bool startTouch() {
    // Strap INT low for 0x5d and allow time for the GT911 to synchronize.
    // The factory configuration already matches the landscape display.
    pinMode(TouchReset, OUTPUT);
    digitalWrite(TouchReset, LOW);
    delay(20);
    pinMode(TouchInt, OUTPUT);
    digitalWrite(TouchInt, LOW);
    delay(2);
    digitalWrite(TouchReset, HIGH);
    delay(60);
    pinMode(TouchInt, INPUT);
    delay(100);

    if (!Wire.begin(TouchSda, TouchScl, 400000)) return false;
    Wire.setTimeOut(10);
    const uint8_t candidates[] = {0x5d, 0x14};
    for (uint8_t candidate : candidates) {
        address = candidate;
        if (probeTouch()) return true;
    }
    address = 0;
    return false;
}

bool startupError(const char* message) {
    Serial.println(message);
    lcd.setCursor(18, 110);
    lcd.setTextColor(0xffff);
    lcd.setTextSize(2);
    lcd.print(message);
    return false;
}
}  // namespace

bool begin() {
    pinMode(Backlight, OUTPUT);
    digitalWrite(Backlight, LOW);
    if (!lcd.begin(32000000) || lcd.width() != Width || lcd.height() != Height) {
        Serial.println("NV3041A initialization failed");
        return false;
    }
    lcd.fillScreen(0);
    digitalWrite(Backlight, HIGH);
    if (!startTouch()) return startupError("GT911 touch unavailable");
    frame = static_cast<uint16_t*>(heap_caps_calloc(
        Width * Height, sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!frame) return startupError("Check OPI PSRAM setting");
    return true;
}

uint16_t* pixels() { return frame; }

void present() {
    // The mutable overload streams one window through Arduino_GFX's internal
    // DMA buffer, doing the RGB565 byte swap in batches without a frame copy.
    if (frame) lcd.draw16bitRGBBitmap(0, 0, frame, Width, Height);
}

bool touch(int& x, int& y) {
    static uint32_t lastPoll = 0;
    static int lastX = 0, lastY = 0;
    static bool down = false;
    static unsigned errors = 0;
    const uint32_t now = millis();
    if (address && now - lastPoll >= 8) {
        lastPoll = now;
        uint8_t report[6];  // Status, track ID, X and Y in little-endian order.
        bool ok = readRegister(PointInfo, report, sizeof report);
        // With no new report, preserve the current contact across frames.
        if (ok && (report[0] & 0x80)) {
            selectRegister(PointInfo);
            Wire.write(uint8_t{0});
            ok = Wire.endTransmission() == 0;
            if (ok) {
                const int px = report[2] | (report[3] << 8);
                const int py = report[4] | (report[5] << 8);
                down = (report[0] & 15) == 1 && px < Width && py < Height;
                if (down) {
                    lastX = px;
                    lastY = py;
                }
            }
        }
        if (ok) errors = 0;
        else if (++errors >= 3) down = false;
    }
    x = lastX;
    y = lastY;
    return down;
}
#if SUGAR_RUSH_TESTS
bool touchOnline() { return probeTouch(); }
#endif
}  // namespace Board
