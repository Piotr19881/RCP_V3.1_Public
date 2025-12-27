#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include "config.h"
#include "ui_theme.h"

// ===============================================
// DISPLAY INSTANCE
// ===============================================

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

// ===============================================
// SPI MANAGEMENT HELPERS
// ===============================================

// Disable other SPI devices before TFT operations
inline void displayBeginTransaction() {
    digitalWrite(TOUCH_CS, HIGH);   // Disable touch
    digitalWrite(RF_SDA, HIGH);     // Disable RFID
}

// Re-enable other SPI devices after TFT operations
inline void displayEndTransaction() {
    // Other devices will be enabled when needed by their drivers
}

// ===============================================
// INITIALIZATION
// ===============================================

bool displayInit() {
    DEBUG_PRINTLN("[DISPLAY] Initializing TFT...");
    
    // Disable other SPI devices first
    pinMode(TOUCH_CS, OUTPUT);
    digitalWrite(TOUCH_CS, HIGH);  // Disable touch
    pinMode(RF_SDA, OUTPUT);
    digitalWrite(RF_SDA, HIGH);    // Disable RFID
    
    // Initialize SPI bus with lower frequency for stability
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI);
    SPI.setFrequency(20000000);  // 20 MHz - safe frequency
    
    // Small delay for SPI to stabilize
    delay(100);
    
    // Initialize TFT
    tft.begin(40000000);  // Set TFT SPI frequency to 40 MHz
    
    // Small delay after init
    delay(50);
    
    // Set rotation: 0=portrait, 1=landscape, 2=portrait flipped, 3=landscape flipped
    tft.setRotation(TFT_ROTATION);
    
    DEBUG_PRINTF("[DISPLAY] Rotation set to: %d\n", TFT_ROTATION);
    
    // Clear screen to black
    displayBeginTransaction();
    tft.fillScreen(ILI9341_BLACK);
    displayEndTransaction();
    
    // Test pattern to verify display works
    delay(100);
    
    // Clear again
    displayBeginTransaction();
    tft.fillScreen(COLOR_BG_DARK);
    displayEndTransaction();
    
    DEBUG_PRINTLN("[DISPLAY] TFT initialized successfully");
    DEBUG_PRINTF("[DISPLAY] Width: %d, Height: %d\n", tft.width(), tft.height());
    
    return true;
}

// ===============================================
// BASIC DRAWING FUNCTIONS
// ===============================================

void displayClear(uint16_t color) {
    displayBeginTransaction();
    tft.fillScreen(color);
    displayEndTransaction();
}

void displayFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    displayBeginTransaction();
    tft.fillRect(x, y, w, h, color);
    displayEndTransaction();
}

void displayDrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    displayBeginTransaction();
    tft.drawRect(x, y, w, h, color);
    displayEndTransaction();
}

void displayDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color) {
    displayBeginTransaction();
    tft.drawRoundRect(x, y, w, h, r, color);
    displayEndTransaction();
}

void displayFillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color) {
    displayBeginTransaction();
    tft.fillRoundRect(x, y, w, h, r, color);
    displayEndTransaction();
}

void displayDrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    displayBeginTransaction();
    tft.drawLine(x0, y0, x1, y1, color);
    displayEndTransaction();
}

void displayDrawCircle(int16_t x, int16_t y, int16_t r, uint16_t color) {
    displayBeginTransaction();
    tft.drawCircle(x, y, r, color);
    displayEndTransaction();
}

void displayFillCircle(int16_t x, int16_t y, int16_t r, uint16_t color) {
    displayBeginTransaction();
    tft.fillCircle(x, y, r, color);
    displayEndTransaction();
}

void displayDrawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color) {
    displayBeginTransaction();
    tft.drawTriangle(x0, y0, x1, y1, x2, y2, color);
    displayEndTransaction();
}

void displayFillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color) {
    displayBeginTransaction();
    tft.fillTriangle(x0, y0, x1, y1, x2, y2, color);
    displayEndTransaction();
}

// ===============================================
// TEXT FUNCTIONS
// ===============================================

void displaySetCursor(int16_t x, int16_t y) {
    tft.setCursor(x, y);
}

void displaySetTextColor(uint16_t color) {
    tft.setTextColor(color);
}

void displaySetTextSize(uint8_t size) {
    tft.setTextSize(size);
}

void displaySetTextWrap(bool wrap) {
    tft.setTextWrap(wrap);
}

// ===============================================
// TEXT PRINTING WITH SPI PROTECTION
// ===============================================

void displayPrint(const char* text) {
    displayBeginTransaction();
    tft.print(text);
    displayEndTransaction();
}

void displayPrint(String text) {
    displayBeginTransaction();
    tft.print(text);
    displayEndTransaction();
}

void displayPrintln(const char* text) {
    displayBeginTransaction();
    tft.println(text);
    displayEndTransaction();
}

void displayPrintln(String text) {
    displayBeginTransaction();
    tft.println(text);
    displayEndTransaction();
}

// ===============================================
// CENTERED TEXT
// ===============================================

void displayPrintCentered(const char* text, int16_t y, uint8_t size, uint16_t color) {
    displayBeginTransaction();
    
    tft.setTextSize(size);
    tft.setTextColor(color);
    
    int16_t x1, y1;
    uint16_t w, h;
    tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
    
    int16_t x = (SCREEN_WIDTH - w) / 2;
    tft.setCursor(x, y);
    tft.print(text);
    
    displayEndTransaction();
}

void displayPrintCentered(String text, int16_t y, uint8_t size, uint16_t color) {
    displayPrintCentered(text.c_str(), y, size, color);
}

// ===============================================
// BUTTON DRAWING
// ===============================================

void displayDrawButton(int16_t x, int16_t y, int16_t w, int16_t h, 
                       const char* label, uint16_t bgColor, 
                       uint16_t textColor, bool pressed) {
    displayBeginTransaction();
    
    // Draw button background
    uint16_t color = pressed ? COLOR_BUTTON_ACTIVE : bgColor;
    tft.fillRoundRect(x, y, w, h, BUTTON_RADIUS, color);
    
    // Draw button border
    tft.drawRoundRect(x, y, w, h, BUTTON_RADIUS, COLOR_BUTTON_BORDER);
    
    // Draw label (centered)
    tft.setTextSize(FONT_SIZE_BUTTON);
    tft.setTextColor(textColor);
    
    int16_t x1, y1;
    uint16_t tw, th;
    tft.getTextBounds(label, 0, 0, &x1, &y1, &tw, &th);
    
    int16_t tx = x + (w - tw) / 2;
    int16_t ty = y + (h - th) / 2;
    
    tft.setCursor(tx, ty);
    tft.print(label);
    
    displayEndTransaction();
}

// ===============================================
// HEADER DRAWING
// ===============================================

void displayDrawHeader(const char* title) {
    displayBeginTransaction();
    
    // Draw header background
    tft.fillRect(0, 0, SCREEN_WIDTH, HEADER_HEIGHT, COLOR_HEADER);
    
    // Draw header text
    tft.setTextSize(HEADER_TEXT_SIZE);
    tft.setTextColor(COLOR_TEXT_WHITE);
    
    int16_t x1, y1;
    uint16_t w, h;
    tft.getTextBounds(title, 0, 0, &x1, &y1, &w, &h);
    
    int16_t x = (SCREEN_WIDTH - w) / 2;
    int16_t y = (HEADER_HEIGHT - h) / 2;
    
    tft.setCursor(x, y);
    tft.print(title);
    
    // Draw separator line
    tft.drawLine(0, HEADER_HEIGHT, SCREEN_WIDTH, HEADER_HEIGHT, COLOR_BORDER);
    
    displayEndTransaction();
}

// ===============================================
// PROGRESS/SPINNER
// ===============================================

void displayDrawSpinner(int16_t x, int16_t y, int16_t radius, uint16_t color, uint8_t segments) {
    displayBeginTransaction();
    
    static uint8_t angle = 0;
    
    for (uint8_t i = 0; i < segments; i++) {
        float a = (angle + i * (360 / segments)) * 0.0174533;  // Convert to radians
        int16_t x1 = x + cos(a) * radius;
        int16_t y1 = y + sin(a) * radius;
        
        uint8_t brightness = 255 - (i * (255 / segments));
        uint16_t segColor = tft.color565(
            (color >> 11) * brightness / 255,
            ((color >> 5) & 0x3F) * brightness / 255,
            (color & 0x1F) * brightness / 255
        );
        
        tft.fillCircle(x1, y1, 3, segColor);
    }
    
    angle = (angle + 15) % 360;
    
    displayEndTransaction();
}

// ===============================================
// ICON DRAWING
// ===============================================

void displayDrawWiFiIcon(int16_t x, int16_t y, int bars, uint16_t color) {
    displayBeginTransaction();
    
    // Draw WiFi signal bars (0-4)
    for (int i = 0; i < bars; i++) {
        int h = 3 + i * 2;
        int yy = y + 10 - h;
        tft.fillRect(x + i * 4, yy, 3, h, color);
    }
    
    displayEndTransaction();
}

void displayDrawLockIcon(int16_t x, int16_t y, uint16_t color) {
    displayBeginTransaction();
    
    // Draw simple lock icon
    tft.drawRect(x + 2, y + 4, 6, 6, color);
    tft.drawRect(x + 3, y + 5, 4, 4, color);
    tft.drawLine(x + 3, y + 3, x + 3, y + 4, color);
    tft.drawLine(x + 7, y + 3, x + 7, y + 4, color);
    tft.drawPixel(x + 4, y + 2, color);
    tft.drawPixel(x + 5, y + 2, color);
    tft.drawPixel(x + 6, y + 2, color);
    
    displayEndTransaction();
}
