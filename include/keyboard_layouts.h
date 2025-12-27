#ifndef KEYBOARD_LAYOUTS_H
#define KEYBOARD_LAYOUTS_H

// ===============================================
// KEYBOARD LAYOUTS
// ===============================================

// Alphabetic Layout - 4 rows (Lowercase)
const char KEYBOARD_ALPHA_ROW_1[] = "abcdefgh";
const char KEYBOARD_ALPHA_ROW_2[] = "ijklmnop";
const char KEYBOARD_ALPHA_ROW_3[] = "qrstuvwx";
const char KEYBOARD_ALPHA_ROW_4[] = "yz@._-+=";

// Alphabetic Layout - 4 rows (Uppercase)
const char KEYBOARD_ALPHA_UPPER_ROW_1[] = "ABCDEFGH";
const char KEYBOARD_ALPHA_UPPER_ROW_2[] = "IJKLMNOP";
const char KEYBOARD_ALPHA_UPPER_ROW_3[] = "QRSTUVWX";
const char KEYBOARD_ALPHA_UPPER_ROW_4[] = "YZ@._-+=";

// QWERTY Layout (Lowercase) - LEGACY
const char KEYBOARD_QWERTY_ROW_1[] = "qwertyuiop";
const char KEYBOARD_QWERTY_ROW_2[] = "asdfghjkl@";
const char KEYBOARD_QWERTY_ROW_3[] = "zxcvbnm._";

// QWERTY Layout (Uppercase)
const char KEYBOARD_QWERTY_UPPER_ROW_1[] = "QWERTYUIOP";
const char KEYBOARD_QWERTY_UPPER_ROW_2[] = "ASDFGHJKL@";
const char KEYBOARD_QWERTY_UPPER_ROW_3[] = "ZXCVBNM._";

// Numeric/Symbols Layout - 2 rows for WiFi passwords
const char KEYBOARD_NUM_ROW_1[] = "1234567890";
const char KEYBOARD_NUM_ROW_2[] = "!@#$%^&*()";
const char KEYBOARD_NUM_ROW_3[] = "-+=[]{}:;'";

// Numeric/Symbols Layout - Extended (not used for now)
const char KEYBOARD_NUM_ROW_4[] = "<>/?\\|~`\"";

// Numeric/Symbols Layout - Page 2 (Optional extended symbols)
const char KEYBOARD_SYM_ROW_1[] = "~`|\\<>/?\"";
const char KEYBOARD_SYM_ROW_2[] = "€£¥₹¢©®™";
const char KEYBOARD_SYM_ROW_3[] = "°•○●□■♠♣♥♦";

// PIN Pad Layout (for PIN entry)
const char KEYBOARD_PIN_ROW_1[] = "12345";
const char KEYBOARD_PIN_ROW_2[] = "67890";

// ===============================================
// KEYBOARD MODES
// ===============================================

enum KeyboardMode {
    KEYBOARD_MODE_LOWERCASE,    // qwerty
    KEYBOARD_MODE_UPPERCASE,    // QWERTY
    KEYBOARD_MODE_NUMERIC,      // 123...
    KEYBOARD_MODE_PIN           // PIN pad (11 digits)
};

// ===============================================
// SPECIAL KEY CODES
// ===============================================

#define KEY_CODE_SHIFT          -1
#define KEY_CODE_MODE_SWITCH    -2      // ABC/123 toggle
#define KEY_CODE_SPACE          -3
#define KEY_CODE_DELETE         -4      // Backspace
#define KEY_CODE_CLEAR          -5      // Clear all
#define KEY_CODE_OK             -6      // Submit
#define KEY_CODE_CANCEL         -7      // Cancel/Back

// ===============================================
// KEYBOARD KEY STRUCTURE
// ===============================================

struct KeyboardKey {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    char character;
    int16_t keyCode;            // For special keys (negative values)
    String label;               // Display label (for special keys)
    
    KeyboardKey() : x(0), y(0), w(0), h(0), character(0), keyCode(0), label("") {}
    
    bool contains(int16_t px, int16_t py) const {
        return (px >= x && px < x + w && py >= y && py < y + h);
    }
    
    bool isSpecialKey() const {
        return keyCode < 0;
    }
};

// ===============================================
// HELPER FUNCTIONS
// ===============================================

// Get keyboard layout for current mode
inline const char* getKeyboardRow(KeyboardMode mode, int row) {
    switch (mode) {
        case KEYBOARD_MODE_LOWERCASE:
            if (row == 0) return KEYBOARD_QWERTY_ROW_1;
            if (row == 1) return KEYBOARD_QWERTY_ROW_2;
            if (row == 2) return KEYBOARD_QWERTY_ROW_3;
            break;
            
        case KEYBOARD_MODE_UPPERCASE:
            if (row == 0) return KEYBOARD_QWERTY_UPPER_ROW_1;
            if (row == 1) return KEYBOARD_QWERTY_UPPER_ROW_2;
            if (row == 2) return KEYBOARD_QWERTY_UPPER_ROW_3;
            break;
            
        case KEYBOARD_MODE_NUMERIC:
            if (row == 0) return KEYBOARD_NUM_ROW_1;
            if (row == 1) return KEYBOARD_NUM_ROW_2;
            if (row == 2) return KEYBOARD_NUM_ROW_3;
            break;
            
        case KEYBOARD_MODE_PIN:
            if (row == 0) return KEYBOARD_PIN_ROW_1;
            if (row == 1) return KEYBOARD_PIN_ROW_2;
            break;
    }
    return "";
}

// Get number of rows for mode
inline int getKeyboardRowCount(KeyboardMode mode) {
    return (mode == KEYBOARD_MODE_PIN) ? 2 : 3;
}

// Check if mode is alphabetic
inline bool isAlphaMode(KeyboardMode mode) {
    return (mode == KEYBOARD_MODE_LOWERCASE || mode == KEYBOARD_MODE_UPPERCASE);
}

#endif // KEYBOARD_LAYOUTS_H
