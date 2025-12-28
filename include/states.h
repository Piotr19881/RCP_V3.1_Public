#ifndef STATES_H
#define STATES_H

#include <Arduino.h>

// ===============================================
// SYSTEM STATES
// ===============================================

enum SystemState {
    // Boot & Configuration
    STATE_BOOT,                 // System initialization
    STATE_LANGUAGE_SELECT,      // Language selection (first time)
    STATE_MODE_SELECTION,       // Offline/Online mode selection
    STATE_OFFLINE_INIT,         // Initialize SD card and SQLite
    STATE_WIFI_CONNECTING,      // Connecting to saved network
    STATE_WIFI_LIST,            // Display WiFi network list
    STATE_WIFI_KEYBOARD,        // WiFi password entry
    STATE_WIFI_ERROR,           // Connection error
    STATE_CONNECTED,            // Connection successful (10s display)
    
    // Main Application
    STATE_IDLE,                 // Main screen - waiting for card/touch
    STATE_PIN_ENTRY,            // PIN code entry
    STATE_PROCESSING,           // Processing (photo + API)
    STATE_RESULT_SUCCESS,       // Success result display
    STATE_RESULT_ERROR,         // Error result display
    
    // Settings (Optional)
    STATE_SETTINGS              // Settings menu
};

// ===============================================
// AUTHENTICATION METHODS
// ===============================================

enum AuthMethod {
    AUTH_NONE,
    AUTH_RFID,
    AUTH_PIN
};

// ===============================================
// DATA STRUCTURES
// ===============================================

// WiFi connection status tracking
enum WiFiConnectionStatus {
    WIFI_STATUS_UNKNOWN = 0,     // Never connected or status unknown
    WIFI_STATUS_OK = 1,          // Last connection successful
    WIFI_STATUS_AUTH_FAILED = 2  // Last connection failed (wrong password)
};

// WiFi Network Information
struct WiFiNetwork {
    String ssid;
    int32_t rssi;
    bool isSecured;
    wifi_auth_mode_t authMode;
    uint8_t channel;
    
    WiFiNetwork() : ssid(""), rssi(-100), isSecured(false), authMode(WIFI_AUTH_OPEN), channel(0) {}
    
    // Helper: Get signal strength as bars (0-4)
    int getSignalBars() const {
        if (rssi >= -50) return 4;      // Excellent
        if (rssi >= -60) return 3;      // Good
        if (rssi >= -70) return 2;      // Fair
        if (rssi >= -80) return 1;      // Weak
        return 0;                        // Poor
    }
    
    // Helper: Get signal color
    uint16_t getSignalColor() const {
        if (rssi >= -50) return 0x07E0;  // Green
        if (rssi >= -60) return 0xAFE5;  // Light Green
        if (rssi >= -70) return 0xFFE0;  // Yellow
        if (rssi >= -80) return 0xFD20;  // Orange
        return 0xF800;                    // Red
    }
};

// Authentication Data
struct AuthData {
    AuthMethod method;
    String uid;                 // RFID UID (hex string with spaces)
    String pin;                 // PIN code (11 digits)
    String filename;            // Photo filename
    unsigned long timestamp;    // Timestamp of auth attempt
    
    AuthData() : method(AUTH_NONE), uid(""), pin(""), filename(""), timestamp(0) {}
    
    void reset() {
        method = AUTH_NONE;
        uid = "";
        pin = "";
        filename = "";
        timestamp = 0;
    }
};

// API Response
struct APIResponse {
    bool success;
    String name;                // User full name
    String message;             // Response message
    String type;                // WEJSCIE / WYJSCIE
    int code;                   // Error code (if any)
    
    APIResponse() : success(false), name(""), message(""), type(""), code(0) {}
    
    void reset() {
        success = false;
        name = "";
        message = "";
        type = "";
        code = 0;
    }
};

// System Context (global state data)
struct SystemContext {
    SystemState currentState;
    SystemState previousState;
    
    // WiFi
    WiFiNetwork selectedNetwork;
    String wifiSSID;
    String wifiPassword;
    WiFiConnectionStatus wifiConnectionStatus;
    int wifiNetworkCount;
    int wifiSelectedIndex;
    
    // Authentication
    AuthData authData;
    APIResponse apiResponse;
    
    // Timers
    unsigned long stateEnterTime;
    unsigned long lastTouchTime;
    unsigned long lastRFIDPoll;
    unsigned long lastReconnectAttempt;
    unsigned long pinLockUntil;
    uint8_t pinFailCount;
    
    // Flags
    bool isConnected;
    bool isProcessing;
    bool needsRedraw;
    bool autoReconnectEnabled;
    int reconnectAttempts;
    bool fromWiFiScreen;  // Track if PIN entry came from WiFi screen
    
    SystemContext() {
        currentState = STATE_BOOT;
        previousState = STATE_BOOT;
        wifiSSID = "";
        wifiPassword = "";
        wifiConnectionStatus = WIFI_STATUS_UNKNOWN;
        wifiNetworkCount = 0;
        wifiSelectedIndex = 0;
        stateEnterTime = 0;
        lastTouchTime = 0;
        lastRFIDPoll = 0;
        lastReconnectAttempt = 0;
        pinLockUntil = 0;
        pinFailCount = 0;
        isConnected = false;
        isProcessing = false;
        needsRedraw = true;
        autoReconnectEnabled = true;
        reconnectAttempts = 0;
        fromWiFiScreen = false;
    }
    
    void changeState(SystemState newState) {
        previousState = currentState;
        currentState = newState;
        stateEnterTime = millis();
        needsRedraw = true;
        
        // Debug logging moved to main.cpp to avoid include order issues
    }
    
    unsigned long getStateElapsedTime() {
        return millis() - stateEnterTime;
    }
    
    bool isStateTimeout(unsigned long timeoutMs) {
        return getStateElapsedTime() >= timeoutMs;
    }
};

// Extern declaration - actual instance is in main.cpp
extern SystemContext g_ctx;

#endif // STATES_H
