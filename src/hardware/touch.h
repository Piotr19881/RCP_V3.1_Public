#ifndef TOUCH_H
#define TOUCH_H

#include <XPT2046_Touchscreen.h>

// Access to touchscreen instance (for calibration)
extern XPT2046_Touchscreen ts;

// Initialization
bool touchInit();

// Update (call in loop)
void touchUpdate();

// Query functions
bool touchIsTouched();
bool touchWasTouched();
int16_t touchGetX();
int16_t touchGetY();
void touchGetPoint(int16_t* x, int16_t* y);
bool touchInRect(int16_t x, int16_t y, int16_t w, int16_t h);

// Long press detection
bool touchIsLongPress(unsigned long durationMs);

// Calibration
void touchSetCalibration(int16_t minX, int16_t maxX, int16_t minY, int16_t maxY);

// Debug
void touchPrintRaw();
TS_Point touchGetRawPoint();

#endif // TOUCH_H
