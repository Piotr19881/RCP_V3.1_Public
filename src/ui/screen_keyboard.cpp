#include "ui/screen_keyboard.h"
#include "keyboard_layouts.h"
#include "hardware/display.h"
#include "ui_theme.h"
#include "config.h"

// ===============================================
// CONSTANTS
// ===============================================

// Use keyboard geometry from ui_theme.h; only keep local offsets here.
// Center keyboard: 10 keys * (28 width) + 9 gaps * 2px = 298px → (320-298)/2 ≈ 11px
static const int KEYBOARD_START_X = 11;
static const int KEYBOARD_START_Y_LOCAL = 40;  // Lift keyboard closer to input, still clear of bottom buttons
static const int INPUT_FIELD_Y = 10;
static const int INPUT_FIELD_HEIGHT = 30;
static const int BOTTOM_BTN_Y = 205;
static const int BOTTOM_BTN_HEIGHT = 30;

// ===============================================
// STATE VARIABLES
// ===============================================

static String targetSSID = "";
static String password = "";
static bool capsLock = false;
static bool numericMode = false;  // false=QWERTY, true=123
static char lastPressedKey = '\0';  // Last pressed key for highlighting
static bool isDeleteMode = false;  // true = red highlight, false = green

// ===============================================
// INITIALIZATION
// ===============================================

void screenKeyboardInit(const char* ssid) {
    targetSSID = String(ssid);
    password = "";
    capsLock = false;
    numericMode = false;
    lastPressedKey = '\0';
    isDeleteMode = false;
    
    DEBUG_PRINTF("[KEYBOARD] Init for SSID: %s\n", ssid);
}

// ===============================================
// DRAWING FUNCTIONS
// ===============================================

void drawInputField() {
    // Background - full width
    displayFillRect(5, INPUT_FIELD_Y, 310, INPUT_FIELD_HEIGHT, COLOR_BG_INPUT);
    displayDrawRect(5, INPUT_FIELD_Y, 310, INPUT_FIELD_HEIGHT, COLOR_BORDER);
    
    // Password dots (small red dots)
    int dotX = 10;
    int dotY = INPUT_FIELD_Y + INPUT_FIELD_HEIGHT / 2;
    
    for (int i = 0; i < password.length(); i++) {
        // Draw small red circle (3px radius)
        displayFillCircle(dotX, dotY, 3, COLOR_ACCENT_RED);
        dotX += 8;  // Space between dots
        
        // Don't overflow screen
        if (dotX > 270) break;
    }
    
    // Backspace button on right
    displayFillRoundRect(280, INPUT_FIELD_Y + 2, 32, INPUT_FIELD_HEIGHT - 4, 3, COLOR_BUTTON_BG);
    displaySetCursor(286, INPUT_FIELD_Y + 8);
    displaySetTextSize(FONT_SIZE_NORMAL);
    displaySetTextColor(COLOR_TEXT_WHITE);
    displayPrint("<-");
}

void drawKey(int16_t x, int16_t y, const char* label, bool isWide = false, bool highlight = false) {
    int16_t width = isWide ? (KEY_WIDTH * 2 + KEY_SPACING) : KEY_WIDTH;
    
    uint16_t bgColor = COLOR_BUTTON_BG;
    if (highlight) {
        bgColor = isDeleteMode ? COLOR_ACCENT_RED : COLOR_ACCENT_GREEN;
    }
    displayFillRoundRect(x, y, width, KEY_HEIGHT, 3, bgColor);
    displayDrawRoundRect(x, y, width, KEY_HEIGHT, 3, COLOR_BORDER);
    
    // Center text
    displaySetTextSize(FONT_SIZE_NORMAL);
    displaySetTextColor(COLOR_TEXT_WHITE);
    
    int16_t textX = x + (width / 2) - (strlen(label) * 6);
    int16_t textY = y + 8;
    displaySetCursor(textX, textY);
    displayPrint(label);
}

void drawKeyboardRow(const char* keys, int row) {
    int16_t y = KEYBOARD_START_Y_LOCAL + row * (KEY_HEIGHT + KEY_SPACING);
    int keyCount = strlen(keys);
    
    for (int i = 0; i < keyCount; i++) {
        int16_t x = KEYBOARD_START_X + i * (KEY_WIDTH + KEY_SPACING);
        
        char label[2] = {keys[i], '\0'};
        bool highlight = (lastPressedKey != '\0' && keys[i] == lastPressedKey);
        
        drawKey(x, y, label, false, highlight);
    }
}

void drawBottomButtons() {
    int16_t y = BOTTOM_BTN_Y;
    
    // Shift button with arrow symbols (only in QWERTY mode)
    if (!numericMode) {
        const char* shiftLabel = capsLock ? "\x1E" : "\x1F";  // ▲ UP ARROW / ▼ DOWN ARROW
        uint16_t shiftColor = capsLock ? COLOR_ACCENT_BLUE : COLOR_BUTTON_BG;
        displayDrawButton(10, y, 35, BOTTOM_BTN_HEIGHT, shiftLabel, shiftColor, COLOR_TEXT_WHITE, false);
    } else {
        // In numeric mode, show mode switch button here
        displayDrawButton(10, y, 35, BOTTOM_BTN_HEIGHT, "ABC", COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
    }
    
    // Mode switch button (123/ABC) - only in QWERTY mode
    if (!numericMode) {
        displayDrawButton(50, y, 35, BOTTOM_BTN_HEIGHT, "123", COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
    }
    
    // Spacebar - with underscore symbol (bracket rotated 90°)
    const char* spaceLabel = "_";
    int spaceX = numericMode ? 50 : 90;
    int spaceW = numericMode ? 125 : 85;
    displayDrawButton(spaceX, y, spaceW, BOTTOM_BTN_HEIGHT, spaceLabel, COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
    
    // OK button
    displayDrawButton(180, y, 55, BOTTOM_BTN_HEIGHT, "OK", COLOR_ACCENT_GREEN, COLOR_TEXT_WHITE, false);
    
    // Cancel button - just "x"
    displayDrawButton(240, y, 70, BOTTOM_BTN_HEIGHT, "x", COLOR_ACCENT_RED, COLOR_TEXT_WHITE, false);
}

void screenKeyboardDraw() {
    displayClear(COLOR_BG_DARK);
    
    // Input field with password dots at top
    drawInputField();
    
    // Keyboard
    if (numericMode) {
        // Numeric layout (2 rows to fit on screen)
        drawKeyboardRow(KEYBOARD_NUM_ROW_1, 0);  // "1234567890"
        drawKeyboardRow(KEYBOARD_NUM_ROW_2, 1);  // "!@#$%^&*()"
        // Row 3 removed to save space - symbols accessible via long press or separate screen
    } else {
        // Alphabetic layout (4 rows)
        drawKeyboardRow(capsLock ? KEYBOARD_ALPHA_UPPER_ROW_1 : KEYBOARD_ALPHA_ROW_1, 0);
        drawKeyboardRow(capsLock ? KEYBOARD_ALPHA_UPPER_ROW_2 : KEYBOARD_ALPHA_ROW_2, 1);
        drawKeyboardRow(capsLock ? KEYBOARD_ALPHA_UPPER_ROW_3 : KEYBOARD_ALPHA_ROW_3, 2);
        drawKeyboardRow(capsLock ? KEYBOARD_ALPHA_UPPER_ROW_4 : KEYBOARD_ALPHA_ROW_4, 3);
    }
    
    // Bottom buttons
    drawBottomButtons();
}

// ===============================================
// TOUCH HANDLING
// ===============================================

int screenKeyboardHandleTouch(int16_t x, int16_t y) {
    DEBUG_PRINTF("[KEYBOARD] Touch at: %d, %d\n", x, y);
    
    // Check backspace button
    if (x >= 280 && x <= 312 && y >= INPUT_FIELD_Y && y <= INPUT_FIELD_Y + INPUT_FIELD_HEIGHT) {
        if (password.length() > 0) {
            // Get last character before removing
            char deletedChar = password.charAt(password.length() - 1);
            password.remove(password.length() - 1);
            lastPressedKey = deletedChar;  // Highlight deleted key
            isDeleteMode = true;  // Red color
            DEBUG_PRINTF("[KEYBOARD] Backspace - deleted: %c\n", deletedChar);
            screenKeyboardDraw();
        }
        return 0;
    }
    
    // Check keyboard keys
    if (y >= KEYBOARD_START_Y_LOCAL && y < KEYBOARD_START_Y_LOCAL + 4 * (KEY_HEIGHT + KEY_SPACING)) {
        int row = (y - KEYBOARD_START_Y_LOCAL) / (KEY_HEIGHT + KEY_SPACING);
        int col = (x - KEYBOARD_START_X) / (KEY_WIDTH + KEY_SPACING);
        
        const char* keys = nullptr;
        if (numericMode) {
            if (row == 0) keys = KEYBOARD_NUM_ROW_1;
            else if (row == 1) keys = KEYBOARD_NUM_ROW_2;
            // Row 2 removed - only 2 rows in numeric mode
        } else {
            if (row == 0) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_1 : KEYBOARD_ALPHA_ROW_1;
            else if (row == 1) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_2 : KEYBOARD_ALPHA_ROW_2;
            else if (row == 2) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_3 : KEYBOARD_ALPHA_ROW_3;
            else if (row == 3) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_4 : KEYBOARD_ALPHA_ROW_4;
        }
        
        if (keys && col >= 0 && col < (int)strlen(keys)) {
            char ch = keys[col];
            
            if (password.length() < WIFI_PASSWORD_MAX_LEN) {
                password += ch;
                lastPressedKey = ch;  // Store last pressed key for highlighting
                isDeleteMode = false;  // Green color for new additions
                DEBUG_PRINTF("[KEYBOARD] Added char: %c\n", ch);
                screenKeyboardDraw();
            }
            return 0;
        }
    }
    
    // Check bottom buttons
    if (y >= BOTTOM_BTN_Y && y <= BOTTOM_BTN_Y + BOTTOM_BTN_HEIGHT) {
        // Shift button (10-45) - only in QWERTY mode
        if (!numericMode && x >= 10 && x <= 45) {
            capsLock = !capsLock;
            lastPressedKey = '\0';  // Clear highlight when changing mode
            DEBUG_PRINTF("[KEYBOARD] Caps lock: %s\n", capsLock ? "ON" : "OFF");
            screenKeyboardDraw();
            return 0;
        }
        
        // 123/ABC button (50-85 in QWERTY, 10-45 in numeric)
        if (numericMode && x >= 10 && x <= 45) {
            numericMode = false;
            lastPressedKey = '\0';
            DEBUG_PRINTLN("[KEYBOARD] Mode: QWERTY");
            screenKeyboardDraw();
            return 0;
        }
        if (!numericMode && x >= 50 && x <= 85) {
            numericMode = true;
            lastPressedKey = '\0';
            DEBUG_PRINTLN("[KEYBOARD] Mode: NUMERIC");
            screenKeyboardDraw();
            return 0;
        }
        
        // Spacebar (90-175 in QWERTY, 50-175 in numeric)
        int spaceStart = numericMode ? 50 : 90;
        if (x >= spaceStart && x <= 175) {
            if (password.length() < WIFI_PASSWORD_MAX_LEN) {
                password += ' ';
                lastPressedKey = ' ';
                isDeleteMode = false;
                DEBUG_PRINTLN("[KEYBOARD] Space");
                screenKeyboardDraw();
            }
            return 0;
        }
        
        // OK button (180-235)
        if (x >= 180 && x <= 235) {
            DEBUG_PRINTLN("[KEYBOARD] OK pressed");
            return 1;
        }
        
        // Cancel button (240-310)
        if (x >= 240 && x <= 310) {
            DEBUG_PRINTLN("[KEYBOARD] Cancel pressed");
            return -1;
        }
    }
    
    return 0;
}

// ===============================================
// GETTERS
// ===============================================

String screenKeyboardGetPassword() {
    return password;
}

void screenKeyboardClear() {
    password = "";
    capsLock = false;
    numericMode = false;
    lastPressedKey = '\0';
    isDeleteMode = false;
}
