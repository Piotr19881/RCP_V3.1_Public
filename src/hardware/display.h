#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_ILI9341.h>

// Initialization
bool displayInit();

// Basic drawing
void displayClear(uint16_t color);
void displayFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void displayDrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void displayDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color);
void displayFillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color);
void displayDrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void displayDrawCircle(int16_t x, int16_t y, int16_t r, uint16_t color);
void displayFillCircle(int16_t x, int16_t y, int16_t r, uint16_t color);
void displayDrawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
void displayFillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);

// Text functions
void displaySetCursor(int16_t x, int16_t y);
void displaySetTextColor(uint16_t color);
void displaySetTextSize(uint8_t size);
void displaySetTextWrap(bool wrap);
void displayPrint(const char* text);
void displayPrint(String text);
void displayPrintln(const char* text);
void displayPrintln(String text);
void displayPrintCentered(const char* text, int16_t y, uint8_t size, uint16_t color);
void displayPrintCentered(String text, int16_t y, uint8_t size, uint16_t color);

// UI elements
void displayDrawButton(int16_t x, int16_t y, int16_t w, int16_t h, 
                       const char* label, uint16_t bgColor, uint16_t textColor, 
                       bool pressed = false);
void displayDrawHeader(const char* title);
void displayDrawSpinner(int16_t x, int16_t y, int16_t radius, uint16_t color, uint8_t segments = 8);

// Icons
void displayDrawWiFiIcon(int16_t x, int16_t y, int bars, uint16_t color);
void displayDrawLockIcon(int16_t x, int16_t y, uint16_t color);

// Utility
Adafruit_ILI9341* displayGetInstance();

#endif // DISPLAY_H
