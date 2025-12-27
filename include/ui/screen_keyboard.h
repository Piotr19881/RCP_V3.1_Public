#ifndef SCREEN_KEYBOARD_H
#define SCREEN_KEYBOARD_H

#include <Arduino.h>

// ===============================================
// KEYBOARD SCREEN
// ===============================================

// Initialize keyboard screen with network SSID
void screenKeyboardInit(const char* ssid);

// Draw the keyboard screen
void screenKeyboardDraw();

// Handle touch input on keyboard
// Returns: 1=OK pressed, -1=Cancel, 0=continue editing
int screenKeyboardHandleTouch(int16_t x, int16_t y);

// Get entered password
String screenKeyboardGetPassword();

// Clear entered password
void screenKeyboardClear();

#endif // SCREEN_KEYBOARD_H
