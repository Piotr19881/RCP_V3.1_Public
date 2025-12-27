#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "ui_theme.h"

// ===============================================
// TOUCH INSTANCE
// ===============================================

XPT2046_Touchscreen ts(TOUCH_CS);

// ===============================================
// CALIBRATION DATA
// ===============================================

struct TouchCalibration {
    int16_t minX;
    int16_t maxX;
    int16_t minY;
    int16_t maxY;
};

TouchCalibration calibration = {
    TS_MINX,
    TS_MAXX,
    TS_MINY,
    TS_MAXY
};

// ===============================================
// TOUCH STATE
// ===============================================

struct TouchState {
    bool isTouched;
    int16_t x;
    int16_t y;
    unsigned long lastTouchTime;
    unsigned long touchStartTime;
};

TouchState touchState = {false, 0, 0, 0, 0};

// ===============================================
// INITIALIZATION
// ===============================================

bool touchInit() {
    DEBUG_PRINTLN("[TOUCH] Initializing XPT2046...");
    
    // Initialize touch controller
    if (!ts.begin()) {
        DEBUG_PRINTLN("[TOUCH] ERROR: XPT2046 not found!");
        return false;
    }
    
    // Set rotation to match display (3 = landscape flipped)
    ts.setRotation(3);
    
    DEBUG_PRINTLN("[TOUCH] Touch screen initialized successfully");
    return true;
}

// ===============================================
// TOUCH READING
// ===============================================

void touchUpdate() {
    if (ts.tirqTouched() && ts.touched()) {
        TS_Point p = ts.getPoint();
        
        // Map raw coordinates to screen coordinates
        touchState.x = map(p.x, calibration.minX, calibration.maxX, 0, SCREEN_WIDTH);
        touchState.y = map(p.y, calibration.minY, calibration.maxY, 0, SCREEN_HEIGHT);
        
        // Constrain to screen bounds
        touchState.x = constrain(touchState.x, 0, SCREEN_WIDTH - 1);
        touchState.y = constrain(touchState.y, 0, SCREEN_HEIGHT - 1);
        
        // Debounce
        unsigned long now = millis();
        if (now - touchState.lastTouchTime > TOUCH_DEBOUNCE_MS) {
            if (!touchState.isTouched) {
                touchState.touchStartTime = now;
            }
            touchState.isTouched = true;
            touchState.lastTouchTime = now;
        }
    } else {
        touchState.isTouched = false;
    }
}

// ===============================================
// TOUCH QUERIES
// ===============================================

bool touchIsTouched() {
    return touchState.isTouched;
}

bool touchWasTouched() {
    // Returns true once per touch (after debounce)
    static bool lastState = false;
    bool result = false;
    
    if (touchState.isTouched && !lastState) {
        result = true;
    }
    
    lastState = touchState.isTouched;
    return result;
}

int16_t touchGetX() {
    return touchState.x;
}

int16_t touchGetY() {
    return touchState.y;
}

void touchGetPoint(int16_t* x, int16_t* y) {
    *x = touchState.x;
    *y = touchState.y;
}

bool touchInRect(int16_t x, int16_t y, int16_t w, int16_t h) {
    return (touchState.x >= x && touchState.x < x + w &&
            touchState.y >= y && touchState.y < y + h);
}

// ===============================================
// LONG PRESS DETECTION
// ===============================================

bool touchIsLongPress(unsigned long durationMs) {
    if (!touchState.isTouched) {
        return false;
    }
    
    unsigned long pressDuration = millis() - touchState.touchStartTime;
    return pressDuration >= durationMs;
}

// ===============================================
// CALIBRATION
// ===============================================

void touchSetCalibration(int16_t minX, int16_t maxX, int16_t minY, int16_t maxY) {
    calibration.minX = minX;
    calibration.maxX = maxX;
    calibration.minY = minY;
    calibration.maxY = maxY;
    
    DEBUG_PRINTF("[TOUCH] Calibration set: X(%d-%d) Y(%d-%d)\n", 
                 minX, maxX, minY, maxY);
}

// ===============================================
// DEBUG
// ===============================================

void touchPrintRaw() {
    if (ts.touched()) {
        TS_Point p = ts.getPoint();
        DEBUG_PRINTF("[TOUCH] Raw: X=%d Y=%d Z=%d | Mapped: X=%d Y=%d\n",
                     p.x, p.y, p.z, touchState.x, touchState.y);
    }
}

TS_Point touchGetRawPoint() {
    if (ts.touched()) {
        return ts.getPoint();
    }
    return TS_Point{0, 0, 0};
}
