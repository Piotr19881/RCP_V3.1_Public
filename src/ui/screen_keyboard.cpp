#include "ui/screen_keyboard.h"
#include "keyboard_layouts.h"
#include "hardware/display.h"
#include "ui_theme.h"
#include "config.h"

// ===============================================
// CONSTANTS
// ===============================================

// Use keyboard geometry from ui_theme.h; calculate offsets dynamically for portrait
static const int INPUT_FIELD_Y = 10;
static const int INPUT_FIELD_HEIGHT = 30;
static const int KEY_W = 26;
static const int KEY_H = 40;
static const int KEY_SPACING_X = 1;
static const int KEY_SPACING_Y = 3;
static const int FREE_ROWS_TOP = 1;    // leave one empty row above
static const int FREE_ROWS_BOTTOM = 2; // leave two empty rows below
static const int BOTTOM_BTN_HEIGHT = 36;

// ===============================================
// STATE VARIABLES
// ===============================================

static String targetSSID = "";
static String password = "";
static bool capsLock = false;
static bool numericMode = false;  // false=QWERTY, true=123
static char lastPressedKey = '\0';  // Last pressed key for highlighting
static bool isDeleteMode = false;  // true = red highlight, false = green

static inline int keyboardRowCount() {
    return numericMode ? 4 : 4;  // Both modes now use 4 rows
}

static inline int keyboardStartY() {
    return INPUT_FIELD_Y + INPUT_FIELD_HEIGHT + FREE_ROWS_TOP * (KEY_H + KEY_SPACING_Y);
}

static inline int keyboardBottomY(int rowCount) {
    return keyboardStartY() + rowCount * KEY_H + (rowCount - 1) * KEY_SPACING_Y;
}

static inline int bottomButtonsY(int rowCount) {
    int y = keyboardBottomY(rowCount) + FREE_ROWS_BOTTOM * (KEY_H + KEY_SPACING_Y);
    int maxY = SCREEN_HEIGHT - BOTTOM_BTN_HEIGHT - 6; // small safety margin from bottom
    return (y > maxY) ? maxY : y;
}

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
    int fieldWidth = SCREEN_WIDTH - 10;
    displayFillRect(5, INPUT_FIELD_Y, fieldWidth, INPUT_FIELD_HEIGHT, COLOR_BG_INPUT);
    displayDrawRect(5, INPUT_FIELD_Y, fieldWidth, INPUT_FIELD_HEIGHT, COLOR_BORDER);
    
    // Password dots (small red dots)
    int dotX = 10;
    int dotY = INPUT_FIELD_Y + INPUT_FIELD_HEIGHT / 2;
    
    for (int i = 0; i < password.length(); i++) {
        // Draw small red circle (3px radius)
        displayFillCircle(dotX, dotY, 3, COLOR_ACCENT_RED);
        dotX += 8;  // Space between dots
        
        // Don't overflow screen
        if (dotX > SCREEN_WIDTH - 40) break;
    }
    
    // Backspace button on right
    int backspaceW = 30;
    int backspaceX = SCREEN_WIDTH - backspaceW - 5;
    displayFillRoundRect(backspaceX, INPUT_FIELD_Y + 2, backspaceW, INPUT_FIELD_HEIGHT - 4, 3, COLOR_BUTTON_BG);
    displaySetCursor(backspaceX + 6, INPUT_FIELD_Y + 8);
    displaySetTextSize(FONT_SIZE_NORMAL);
    displaySetTextColor(COLOR_TEXT_WHITE);
    displayPrint("<-");
}

void drawKey(int16_t x, int16_t y, const char* label, bool isWide = false, bool highlight = false) {
    int16_t width = isWide ? (KEY_W * 2 + KEY_SPACING_X) : KEY_W;
    
    uint16_t bgColor = COLOR_BUTTON_BG;
    if (highlight) {
        bgColor = isDeleteMode ? COLOR_ACCENT_RED : COLOR_ACCENT_GREEN;
    }
    displayFillRoundRect(x, y, width, KEY_H, 3, bgColor);
    displayDrawRoundRect(x, y, width, KEY_H, 3, COLOR_BORDER);
    
    // Center text
    displaySetTextSize(3);
    displaySetTextColor(COLOR_TEXT_WHITE);
    
    int16_t textX = x + (width / 2) - (strlen(label) * 9);
    int16_t textY = y + (KEY_H / 2) - 12;
    displaySetCursor(textX, textY);
    displayPrint(label);
}

void drawKeyboardRow(const char* keys, int row) {
    int16_t y = keyboardStartY() + row * (KEY_H + KEY_SPACING_Y);
    int keyCount = strlen(keys);
    int rowWidth = keyCount * (KEY_W + KEY_SPACING_X) - KEY_SPACING_X;
    int16_t minMargin = KEY_W + KEY_SPACING_X; // keep one empty column on each side
    int16_t startX = (SCREEN_WIDTH - rowWidth) / 2;
    if (startX < minMargin) {
        startX = minMargin;
    }
    
    for (int i = 0; i < keyCount; i++) {
        int16_t x = startX + i * (KEY_W + KEY_SPACING_X);
        char label[2] = {keys[i], '\0'};
        bool highlight = (lastPressedKey != '\0' && keys[i] == lastPressedKey);
        drawKey(x, y, label, false, highlight);
    }
}

void drawBottomButtons() {
    int rowCount = keyboardRowCount();
    int16_t y = bottomButtonsY(rowCount);

    // Layout for 240px width: [Shift][Mode][Space][OK][Cancel]
    int x = 6;
    const int gap = 4;
    const int shiftW = 34;
    const int modeW = 34;
    const int spaceW = 76;
    const int okW = 36;
    const int cancelW = 32;

    // Shift / ABC button
    if (!numericMode) {
        const char* shiftLabel = capsLock ? "\x1E" : "\x1F";  // ▲ / ▼
        uint16_t shiftColor = capsLock ? COLOR_ACCENT_BLUE : COLOR_BUTTON_BG;
        displayDrawButton(x, y, shiftW, BOTTOM_BTN_HEIGHT, shiftLabel, shiftColor, COLOR_TEXT_WHITE, false);
    } else {
        displayDrawButton(x, y, shiftW, BOTTOM_BTN_HEIGHT, "ABC", COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
    }
    x += shiftW + gap;

    // Mode switch (123/ABC)
    if (!numericMode) {
        displayDrawButton(x, y, modeW, BOTTOM_BTN_HEIGHT, "123", COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
    }
    x += modeW + gap;

    // Spacebar
    displayDrawButton(x, y, spaceW, BOTTOM_BTN_HEIGHT, "_", COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
    x += spaceW + gap;

    // OK button
    displayDrawButton(x, y, okW, BOTTOM_BTN_HEIGHT, "OK", COLOR_ACCENT_GREEN, COLOR_TEXT_WHITE, false);
    x += okW + gap;

    // Cancel button
    displayDrawButton(x, y, cancelW, BOTTOM_BTN_HEIGHT, "x", COLOR_ACCENT_RED, COLOR_TEXT_WHITE, false);
}

void screenKeyboardDraw() {
    displayClear(COLOR_BG_DARK);
    
    // Input field with password dots at top
    drawInputField();
    
    // Keyboard
    if (numericMode) {
        // Numeric layout (4 rows)
        drawKeyboardRow(KEYBOARD_NUM_ROW_1, 0);
        drawKeyboardRow(KEYBOARD_NUM_ROW_2, 1);
        drawKeyboardRow(KEYBOARD_NUM_ROW_3, 2);
        drawKeyboardRow(KEYBOARD_NUM_ROW_4, 3);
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
    int backspaceW = 30;
    int backspaceX = SCREEN_WIDTH - backspaceW - 5;
    if (x >= backspaceX && x <= backspaceX + backspaceW && y >= INPUT_FIELD_Y && y <= INPUT_FIELD_Y + INPUT_FIELD_HEIGHT) {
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
    int rowCount = keyboardRowCount();
    int rowHeight = (KEY_H + KEY_SPACING_Y);
    int startY = keyboardStartY();
    const int TOUCH_PADDING = 6;  // Extra tolerance for touch detection
    const int TOP_ROW_EXTRA_PADDING = 8;  // Extra padding for top row
    
    if (y >= startY - TOP_ROW_EXTRA_PADDING && y < startY + rowCount * rowHeight + TOUCH_PADDING) {
        int row = (y - startY + TOP_ROW_EXTRA_PADDING) / rowHeight;
        if (row < 0) row = 0;
        if (row >= rowCount) row = rowCount - 1;
        
        const char* keys = nullptr;
        if (numericMode) {
            if (row == 0) keys = KEYBOARD_NUM_ROW_1;
            else if (row == 1) keys = KEYBOARD_NUM_ROW_2;
            else if (row == 2) keys = KEYBOARD_NUM_ROW_3;
            else if (row == 3) keys = KEYBOARD_NUM_ROW_4;
        } else {
            if (row == 0) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_1 : KEYBOARD_ALPHA_ROW_1;
            else if (row == 1) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_2 : KEYBOARD_ALPHA_ROW_2;
            else if (row == 2) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_3 : KEYBOARD_ALPHA_ROW_3;
            else if (row == 3) keys = capsLock ? KEYBOARD_ALPHA_UPPER_ROW_4 : KEYBOARD_ALPHA_ROW_4;
        }

        if (keys) {
            int keyCount = strlen(keys);
            int rowWidth = keyCount * (KEY_W + KEY_SPACING_X) - KEY_SPACING_X;
            int16_t minMargin = KEY_W + KEY_SPACING_X;
            int16_t startX = (SCREEN_WIDTH - rowWidth) / 2;
            if (startX < minMargin) {
                startX = minMargin;
            }
            
            // Find which key was pressed with padding tolerance
            // Extra padding for first row (top row has touch issues)
            int xPadding = (row == 0) ? TOUCH_PADDING + 2 : TOUCH_PADDING;
            for (int i = 0; i < keyCount; i++) {
                int16_t keyX = startX + i * (KEY_W + KEY_SPACING_X);
                if (x >= keyX - xPadding && x <= keyX + KEY_W + xPadding) {
                    char ch = keys[i];
                    if (password.length() < WIFI_PASSWORD_MAX_LEN) {
                        password += ch;
                        lastPressedKey = ch;
                        isDeleteMode = false;
                        DEBUG_PRINTF("[KEYBOARD] Added char: %c\n", ch);
                        screenKeyboardDraw();
                    }
                    return 0;
                }
            }
        }
    }
    
    // Check bottom buttons
    int btnY = bottomButtonsY(keyboardRowCount());
    const int BTN_PADDING = 10;  // Extra tolerance for button touches (bottom row needs more)
    if (y >= btnY - BTN_PADDING && y <= btnY + BOTTOM_BTN_HEIGHT + BTN_PADDING) {
        int xPos = 6;
        const int gap = 4;
        const int shiftW = 34;
        const int modeW = 34;
        const int spaceW = 76;
        const int okW = 36;
        const int cancelW = 32;

        // Shift / ABC
        if (!numericMode) {
            if (x >= xPos - BTN_PADDING && x <= xPos + shiftW + BTN_PADDING) {
                capsLock = !capsLock;
                lastPressedKey = '\0';
                DEBUG_PRINTF("[KEYBOARD] Caps lock: %s\n", capsLock ? "ON" : "OFF");
                screenKeyboardDraw();
                return 0;
            }
        } else {
            if (x >= xPos - BTN_PADDING && x <= xPos + shiftW + BTN_PADDING) {
                numericMode = false;
                lastPressedKey = '\0';
                screenKeyboardDraw();
                return 0;
            }
        }

        xPos += shiftW + gap;

        // Mode switch (only visible in QWERTY)
        if (!numericMode) {
            if (x >= xPos - BTN_PADDING && x <= xPos + modeW + BTN_PADDING) {
                numericMode = true;
                lastPressedKey = '\0';
                DEBUG_PRINTLN("[KEYBOARD] Mode: NUMERIC");
                screenKeyboardDraw();
                return 0;
            }
        }
        xPos += modeW + gap;

        // Spacebar
        if (x >= xPos - BTN_PADDING && x <= xPos + spaceW + BTN_PADDING) {
            if (password.length() < WIFI_PASSWORD_MAX_LEN) {
                password += ' ';
                lastPressedKey = ' ';
                isDeleteMode = false;
                DEBUG_PRINTLN("[KEYBOARD] Space");
                screenKeyboardDraw();
            }
            return 0;
        }
        xPos += spaceW + gap;

        // OK
        if (x >= xPos - BTN_PADDING && x <= xPos + okW + BTN_PADDING) {
            DEBUG_PRINTLN("[KEYBOARD] OK pressed");
            return 1;
        }
        xPos += okW + gap;

        // Cancel
        if (x >= xPos - BTN_PADDING && x <= xPos + cancelW + BTN_PADDING) {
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
