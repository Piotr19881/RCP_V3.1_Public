#include "ui/screen_pin.h"
#include "hardware/display.h"
#include "states.h"
#include "ui_theme.h"
#include "storage/preferences.h"
#include "config.h"
#include <Arduino.h>

// Forward declarations
void buzzerBeepPattern(int count, int onMs, int offMs);

// PIN display area
#define PIN_DISPLAY_Y 30
#define PIN_DISPLAY_HEIGHT 50

// Numeric keypad layout (4 rows × 3 buttons - phone style)
#define NUM_BTN_WIDTH 70
#define NUM_BTN_HEIGHT 45
#define NUM_BTN_SPACING 6
#define NUM_START_X 10
#define NUM_START_Y 110

// Delete button (integrated in keypad)
#define DEL_BTN_WIDTH 70
#define DEL_BTN_HEIGHT NUM_BTN_HEIGHT

// Keypad layout: 1-2-3, 4-5-6, 7-8-9, <-0-OK
const char* numKeys[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", "OK"};
const int keypadLayout[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, -1, 0, -2}; // -1=delete, -2=OK

void screenPinDraw() {
    displayClear(COLOR_BG_DARK);
    
    // Header
    displayPrintCentered("Wprowadz KOD PIN", 5, 2, COLOR_TEXT_WHITE);
    
    // PIN display area with border - full width
    int fieldWidth = SCREEN_WIDTH - 20;
    displayFillRoundRect(10, PIN_DISPLAY_Y, fieldWidth, PIN_DISPLAY_HEIGHT, 8, COLOR_BUTTON_BG);
    displayDrawRoundRect(10, PIN_DISPLAY_Y, fieldWidth, PIN_DISPLAY_HEIGHT, 8, COLOR_ACCENT_BLUE);
    
    // Display entered PIN digits (fit to width, shrink font if long)
    if (!g_ctx.authData.pin.isEmpty()) {
        String pinShown = g_ctx.authData.pin;
        uint8_t size = (pinShown.length() > 8) ? 2 : 3;
        int maxWidth = SCREEN_WIDTH - 40;
        while (TEXT_WIDTH(pinShown, size) > maxWidth && pinShown.length() > 0) {
            pinShown.remove(0, 1); // keep rightmost digits
        }
        displaySetCursor(20, PIN_DISPLAY_Y + 15);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displaySetTextSize(size);
        displayPrint(pinShown);
    }
    
    // Draw numeric buttons (4 rows × 3 buttons - phone keypad style)
    for (int i = 0; i < 12; i++) {
        int row = i / 3;
        int col = i % 3;
        
        int x = NUM_START_X + col * (NUM_BTN_WIDTH + NUM_BTN_SPACING);
        int y = NUM_START_Y + row * (NUM_BTN_HEIGHT + NUM_BTN_SPACING);
        
        // Button color: red for delete, green for OK, blue for numbers
        uint16_t btnColor = COLOR_ACCENT_BLUE;
        if (i == 9) btnColor = COLOR_ACCENT_RED;      // Delete
        else if (i == 11) btnColor = COLOR_ACCENT_GREEN;  // OK
        
        // Button background
        displayFillRoundRect(x, y, NUM_BTN_WIDTH, NUM_BTN_HEIGHT, 8, btnColor);
        displayDrawRoundRect(x, y, NUM_BTN_WIDTH, NUM_BTN_HEIGHT, 8, COLOR_TEXT_WHITE);
        
        // Button text (centered)
        displaySetTextSize(3);
        displaySetTextColor(COLOR_TEXT_WHITE);
        
        int textLen = strlen(numKeys[i]);
        int textX = x + (NUM_BTN_WIDTH / 2) - (textLen * 9);
        int textY = y + (NUM_BTN_HEIGHT / 2) - 12;
        displaySetCursor(textX, textY);
        displayPrint(numKeys[i]);
    }
}

void screenPinUpdate() {
    // Redraw only the PIN display area
    int fieldWidth = SCREEN_WIDTH - 20;
    displayFillRoundRect(10, PIN_DISPLAY_Y, fieldWidth, PIN_DISPLAY_HEIGHT, 8, COLOR_BUTTON_BG);
    displayDrawRoundRect(10, PIN_DISPLAY_Y, fieldWidth, PIN_DISPLAY_HEIGHT, 8, COLOR_ACCENT_BLUE);
    
    if (!g_ctx.authData.pin.isEmpty()) {
        String pinShown = g_ctx.authData.pin;
        uint8_t size = (pinShown.length() > 8) ? 2 : 3;
        int maxWidth = SCREEN_WIDTH - 40;
        while (TEXT_WIDTH(pinShown, size) > maxWidth && pinShown.length() > 0) {
            pinShown.remove(0, 1); // keep rightmost digits
        }
        displaySetCursor(20, PIN_DISPLAY_Y + 15);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displaySetTextSize(size);
        displayPrint(pinShown);
    }
}

void screenPinHandleTouch(int x, int y) {
    // Update last interaction time
    g_ctx.lastTouchTime = millis();
    
    const int TOUCH_PADDING = 5;
    
    // Check all 12 buttons (4 rows x 3 cols)
    for (int i = 0; i < 12; i++) {
        int row = i / 3;
        int col = i % 3;
        
        int btnX = NUM_START_X + col * (NUM_BTN_WIDTH + NUM_BTN_SPACING);
        int btnY = NUM_START_Y + row * (NUM_BTN_HEIGHT + NUM_BTN_SPACING);
        
        if (x >= btnX - TOUCH_PADDING && x <= btnX + NUM_BTN_WIDTH + TOUCH_PADDING &&
            y >= btnY - TOUCH_PADDING && y <= btnY + NUM_BTN_HEIGHT + TOUCH_PADDING) {
            
            int keyCode = keypadLayout[i];
            
            if (keyCode == -1) {
                // Delete button
                if (g_ctx.authData.pin.length() > 0) {
                    g_ctx.authData.pin.remove(g_ctx.authData.pin.length() - 1);
                    screenPinUpdate();
                }
            } else if (keyCode == -2) {
                // OK button - validate PIN
                if (g_ctx.authData.pin.length() == 11) {
                    // Check if it's the settings access PIN
                    String settingsPIN = storageGetSettingsPIN();
                    if (g_ctx.authData.pin == settingsPIN) {
                        DEBUG_PRINTLN("[PIN] Settings PIN detected - opening settings menu");
                        buzzerBeepPattern(1, 100, 0);
                        g_ctx.fromWiFiScreen = false;  // Clear flag
                        g_ctx.changeState(STATE_SETTINGS);
                    } else if (g_ctx.fromWiFiScreen) {
                        // Wrong PIN from WiFi screen - return to WiFi with error feedback
                        DEBUG_PRINTLN("[PIN] Wrong PIN from WiFi screen - returning to WiFi");
                        buzzerBeepPattern(3, 100, 100);  // Error beep
                        displayClear(COLOR_BG_DARK);
                        displayPrintCentered("NIEPRAWIDLOWY KOD", SCREEN_HEIGHT / 2 - 10, FONT_SIZE_NORMAL, COLOR_ACCENT_RED);
                        displayPrintCentered("Powrot do sieci...", SCREEN_HEIGHT / 2 + 20, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
                        delay(2000);
                        g_ctx.authData.pin = "";  // Clear PIN
                        g_ctx.fromWiFiScreen = false;  // Clear flag
                        g_ctx.changeState(STATE_WIFI_LIST);
                    } else {
                        // Normal authentication
                        DEBUG_PRINTLN("[PIN] Normal authentication - processing");
                        buzzerBeepPattern(1, 100, 0);
                        g_ctx.currentState = STATE_PROCESSING;
                        g_ctx.needsRedraw = true;
                    }
                }
            } else if (keyCode >= 0 && keyCode <= 9) {
                // Number button
                if (g_ctx.authData.pin.length() < 11) {
                    g_ctx.authData.pin += String(keyCode);
                    screenPinUpdate();
                }
            }
            return;
        }
    }
}
