#ifndef UI_THEME_H
#define UI_THEME_H

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// ===============================================
// COLOR DEFINITIONS (RGB565 format)
// ===============================================

// Background Colors
#define COLOR_BG_DARK           0x0000      // Black
#define COLOR_BG_LIGHT          0x2104      // Dark Gray
#define COLOR_BG_MEDIUM         0x4208      // Medium Gray
#define COLOR_BG_INPUT          0x18C3      // Input field background

// Text Colors
#define COLOR_TEXT_WHITE        0xFFFF      // White
#define COLOR_TEXT_GRAY         0x8410      // Gray
#define COLOR_TEXT_DARK         0x4208      // Dark Gray
#define COLOR_TEXT_BLACK        0x0000      // Black
#define COLOR_TEXT_HIGHLIGHT    0x04FF      // Blue highlight
#define COLOR_TEXT_DIM          0x6B6D      // Dimmed text
#define COLOR_TEXT_ERROR        0xF800      // Red error text
#define COLOR_TEXT_WARNING      0xFFE0      // Yellow warning text

// Accent Colors
#define COLOR_ACCENT_BLUE       0x04FF      // Blue
#define COLOR_ACCENT_GREEN      0x07E0      // Green
#define COLOR_ACCENT_RED        0xF800      // Red
#define COLOR_ACCENT_YELLOW     0xFFE0      // Yellow
#define COLOR_ACCENT_ORANGE     0xFD20      // Orange

// UI Element Colors
#define COLOR_BUTTON_BG         0x2965      // Button background
#define COLOR_BUTTON_ACTIVE     0x4A69      // Button pressed
#define COLOR_BUTTON_BORDER     0x6B6D      // Button border
#define COLOR_BORDER            0x4208      // General border
#define COLOR_HEADER            0x1082      // Header background
#define COLOR_SELECTED          0x04FF      // Selected item highlight

// Status Colors
#define COLOR_SUCCESS           0x07E0      // Success (Green)
#define COLOR_ERROR             0xF800      // Error (Red)
#define COLOR_WARNING           0xFFE0      // Warning (Yellow)
#define COLOR_INFO              0x04FF      // Info (Blue)

// WiFi Signal Colors (by strength)
#define COLOR_SIGNAL_EXCELLENT  0x07E0      // Green
#define COLOR_SIGNAL_GOOD       0xAFE5      // Light Green
#define COLOR_SIGNAL_FAIR       0xFFE0      // Yellow
#define COLOR_SIGNAL_WEAK       0xFD20      // Orange
#define COLOR_SIGNAL_POOR       0xF800      // Red

// ===============================================
// FONT SIZES
// ===============================================

#define FONT_SIZE_TINY          1
#define FONT_SIZE_SMALL         1
#define FONT_SIZE_NORMAL        2
#define FONT_SIZE_LARGE         3
#define FONT_SIZE_XLARGE        4

// Specific contexts
#define FONT_SIZE_TITLE         3
#define FONT_SIZE_BUTTON        2
#define FONT_SIZE_KEYBOARD      2
#define FONT_SIZE_STATUS        1

// ===============================================
// LAYOUT DIMENSIONS
// ===============================================

// Screen
#define SCREEN_WIDTH            320
#define SCREEN_HEIGHT           240

// Header
#define HEADER_HEIGHT           30
#define HEADER_TEXT_SIZE        2

// Footer
#define FOOTER_HEIGHT           50
#define FOOTER_Y                (SCREEN_HEIGHT - FOOTER_HEIGHT)

// Padding & Margins
#define PADDING_TINY            2
#define PADDING_SMALL           4
#define PADDING_NORMAL          8
#define PADDING_LARGE           12

// Buttons
#define BUTTON_HEIGHT           40
#define BUTTON_RADIUS           5
#define BUTTON_MARGIN           8

// Input Fields
#define INPUT_HEIGHT            35
#define INPUT_PADDING           8

// List Items
#define LIST_ITEM_HEIGHT        45
#define LIST_ITEM_PADDING       8
#define LIST_MAX_VISIBLE        4

// ===============================================
// KEYBOARD LAYOUT
// ===============================================

// Keyboard dimensions
#define KEY_WIDTH               28
#define KEY_HEIGHT              32
#define KEY_SPACING             2
#define KEY_RADIUS              3

// Special key widths
#define KEY_SPACE_WIDTH         140
#define KEY_SHIFT_WIDTH         35
#define KEY_MODE_WIDTH          45
#define KEY_DELETE_WIDTH        50
#define KEY_OK_WIDTH            50

// Keyboard positioning
#define KEYBOARD_START_Y        100
#define KEYBOARD_ROW_SPACING    (KEY_HEIGHT + KEY_SPACING)

// ===============================================
// UI HELPER MACROS
// ===============================================

// Center text horizontally
#define CENTER_X(textWidth)     ((SCREEN_WIDTH - (textWidth)) / 2)

// Center text vertically
#define CENTER_Y(textHeight)    ((SCREEN_HEIGHT - (textHeight)) / 2)

// Calculate text width (approximate)
#define TEXT_WIDTH(text, size)  ((text).length() * 6 * (size))
#define TEXT_HEIGHT(size)       (8 * (size))

// WiFi signal strength to color
inline uint16_t getSignalColor(int32_t rssi) {
    if (rssi >= -50) return COLOR_SIGNAL_EXCELLENT;
    if (rssi >= -60) return COLOR_SIGNAL_GOOD;
    if (rssi >= -70) return COLOR_SIGNAL_FAIR;
    if (rssi >= -80) return COLOR_SIGNAL_WEAK;
    return COLOR_SIGNAL_POOR;
}

// WiFi signal strength to bars (0-4)
inline int getSignalBars(int32_t rssi) {
    if (rssi >= -50) return 4;
    if (rssi >= -60) return 3;
    if (rssi >= -70) return 2;
    if (rssi >= -80) return 1;
    return 0;
}

// ===============================================
// ANIMATION SETTINGS
// ===============================================

#define ANIM_FADE_STEPS         10
#define ANIM_FADE_DELAY_MS      30
#define ANIM_SLIDE_SPEED        20
#define ANIM_SPINNER_SPEED      100

#endif // UI_THEME_H
