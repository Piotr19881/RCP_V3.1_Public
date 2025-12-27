#ifndef SCREEN_WIFI_LIST_H
#define SCREEN_WIFI_LIST_H

#include <Arduino.h>

// ===============================================
// WIFI LIST SCREEN
// ===============================================

// Initialize WiFi list screen (starts async scan)
void screenWiFiListInit();

// Update scan status (call in loop while scanning)
void screenWiFiListUpdate();

// Draw the WiFi list screen
void screenWiFiListDraw();

// Handle touch input on WiFi list screen
// Returns: true if state should change
bool screenWiFiListHandleTouch(int16_t x, int16_t y);

// Get selected network index (-1 if none)
int screenWiFiListGetSelected();

// Get selected SSID
String screenWiFiListGetSelectedSSID();

// Check if selected network is secured
bool screenWiFiListIsSelectedSecured();

#endif // SCREEN_WIFI_LIST_H
