#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

// Forward declare - defined in states.h
struct WiFiNetwork;

// ===============================================
// WIFI MANAGER FUNCTIONS
// ===============================================

// Initialize WiFi in station mode
void wifiManagerInit();

// Scan for available networks (returns number found, or -1 if in progress)
int wifiScanNetworks(bool async = false);

// Check scan completion status (for async scans)
int wifiScanComplete();

// Delete scan results and free memory
void wifiScanDelete();

// Get scanned network count
int wifiGetNetworkCount();

// Get network info by index (0-based)
WiFiNetwork wifiGetNetwork(int index);

// Get all networks sorted by RSSI (strongest first)
void wifiGetNetworksSorted(WiFiNetwork* networks, int maxCount, int& count);

// Connect to network with timeout (ms)
bool wifiConnect(const char* ssid, const char* password, uint32_t timeoutMs = 10000);

// Disconnect from current network
void wifiDisconnect();

// Get connection status as string
String wifiGetStatusString();

// Check if connected
bool wifiIsConnected();

// Get current IP address as string
String wifiGetIP();

// Get current SSID
String wifiGetSSID();

// Get RSSI of current connection
int32_t wifiGetRSSI();

#endif // WIFI_MANAGER_H
