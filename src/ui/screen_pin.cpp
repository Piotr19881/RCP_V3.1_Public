#include "ui/screen_pin.h"
#include "hardware/display.h"
#include "states.h"
#include "ui_theme.h"
#include <Arduino.h>

// PIN display area
#define PIN_DISPLAY_Y 30
#define PIN_DISPLAY_HEIGHT 50

// Numeric keypad layout (2 rows × 5 buttons)
#define NUM_BTN_WIDTH 60
#define NUM_BTN_HEIGHT 65
#define NUM_BTN_SPACING 4
#define NUM_START_X 5
#define NUM_ROW1_Y 90
#define NUM_ROW2_Y (NUM_ROW1_Y + NUM_BTN_HEIGHT + NUM_BTN_SPACING)

// Delete button
#define DEL_BTN_X 265
#define DEL_BTN_Y PIN_DISPLAY_Y
#define DEL_BTN_WIDTH 50
#define DEL_BTN_HEIGHT PIN_DISPLAY_HEIGHT

const char* numKeys[10] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};

void screenPinDraw() {
    displayClear(COLOR_BG_DARK);
    
    // Header
    displayPrintCentered("Wprowadź KOD PIN", 5, 2, COLOR_TEXT_WHITE);
    
    // PIN display area with border
    displayFillRoundRect(5, PIN_DISPLAY_Y, 255, PIN_DISPLAY_HEIGHT, 8, COLOR_BUTTON_BG);
    displayDrawRoundRect(5, PIN_DISPLAY_Y, 255, PIN_DISPLAY_HEIGHT, 8, COLOR_ACCENT_BLUE);
    
    // Display entered PIN digits
    if (!g_ctx.authData.pin.isEmpty()) {
        displaySetCursor(15, PIN_DISPLAY_Y + 15);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displaySetTextSize(3);
        displayPrint(g_ctx.authData.pin);
    }
    
    // Delete button (X icon)
    displayFillRoundRect(DEL_BTN_X, DEL_BTN_Y, DEL_BTN_WIDTH, DEL_BTN_HEIGHT, 8, COLOR_ERROR);
    displaySetCursor(DEL_BTN_X + 13, DEL_BTN_Y + 15);
    displaySetTextColor(COLOR_TEXT_WHITE);
    displaySetTextSize(3);
    displayPrint("X");
    
    // Draw numeric buttons (2 rows × 5 buttons)
    for (int i = 0; i < 10; i++) {
        int row = i / 5;
        int col = i % 5;
        
        int x = NUM_START_X + col * (NUM_BTN_WIDTH + NUM_BTN_SPACING);
        int y = (row == 0) ? NUM_ROW1_Y : NUM_ROW2_Y;
        
        // Button background
        displayFillRoundRect(x, y, NUM_BTN_WIDTH, NUM_BTN_HEIGHT, 8, COLOR_ACCENT_BLUE);
        displayDrawRoundRect(x, y, NUM_BTN_WIDTH, NUM_BTN_HEIGHT, 8, COLOR_ACCENT_GREEN);
        
        // Button text (centered)
        int textX = x + (NUM_BTN_WIDTH / 2) - 9;
        int textY = y + (NUM_BTN_HEIGHT / 2) - 12;
        displaySetCursor(textX, textY);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displaySetTextSize(3);
        displayPrint(numKeys[i]);
    }
}

void screenPinUpdate() {
    // Redraw only the PIN display area
    displayFillRoundRect(5, PIN_DISPLAY_Y, 255, PIN_DISPLAY_HEIGHT, 8, COLOR_BUTTON_BG);
    displayDrawRoundRect(5, PIN_DISPLAY_Y, 255, PIN_DISPLAY_HEIGHT, 8, COLOR_ACCENT_BLUE);
    
    if (!g_ctx.authData.pin.isEmpty()) {
        displaySetCursor(15, PIN_DISPLAY_Y + 15);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displaySetTextSize(3);
        displayPrint(g_ctx.authData.pin);
    }
}

void screenPinHandleTouch(int x, int y) {
    // Update last interaction time
    g_ctx.lastTouchTime = millis();
    
    // Check delete button
    if (x >= DEL_BTN_X && x <= DEL_BTN_X + DEL_BTN_WIDTH &&
        y >= DEL_BTN_Y && y <= DEL_BTN_Y + DEL_BTN_HEIGHT) {
        if (g_ctx.authData.pin.length() > 0) {
            g_ctx.authData.pin.remove(g_ctx.authData.pin.length() - 1);
            screenPinUpdate();
        }
        return;
    }
    
    // Check numeric buttons
    for (int i = 0; i < 10; i++) {
        int row = i / 5;
        int col = i % 5;
        
        int btnX = NUM_START_X + col * (NUM_BTN_WIDTH + NUM_BTN_SPACING);
        int btnY = (row == 0) ? NUM_ROW1_Y : NUM_ROW2_Y;
        
        if (x >= btnX && x <= btnX + NUM_BTN_WIDTH &&
            y >= btnY && y <= btnY + NUM_BTN_HEIGHT) {
            
            // Add digit if not at max length (11 digits)
            if (g_ctx.authData.pin.length() < 11) {
                g_ctx.authData.pin += numKeys[i][0];
                screenPinUpdate();
            }
            return;
        }
    }
}
