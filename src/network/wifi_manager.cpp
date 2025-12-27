#include "config.h"
#include "network/wifi_manager.h"
#include "states.h"

// ===============================================
// INITIALIZATION
// ===============================================

void wifiManagerInit() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);
    
    DEBUG_PRINTLN("[WIFI_MGR] Initialized in station mode");
}

// ===============================================
// NETWORK SCANNING
// ===============================================

int wifiScanNetworks(bool async) {
    if (async) {
        DEBUG_PRINTLN("[WIFI_MGR] Starting async network scan...");
        // Start async scan - returns immediately
        int result = WiFi.scanNetworks(true, false, false, 300);
        if (result == WIFI_SCAN_RUNNING) {
            DEBUG_PRINTLN("[WIFI_MGR] Async scan started");
            return -1;  // Scan in progress
        } else if (result == WIFI_SCAN_FAILED) {
            DEBUG_PRINTLN("[WIFI_MGR] Async scan failed to start!");
            return 0;
        }
        return result;  // Scan completed immediately (rare)
    } else {
        DEBUG_PRINTLN("[WIFI_MGR] Starting blocking network scan...");
        int n = WiFi.scanNetworks(false, false, false, 300);
        
        if (n == WIFI_SCAN_FAILED) {
            DEBUG_PRINTLN("[WIFI_MGR] Scan failed!");
            return 0;
        }
        
        DEBUG_PRINTF("[WIFI_MGR] Found %d networks\n", n);
        return n;
    }
}

int wifiScanComplete() {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) {
        return -1;  // Still scanning
    } else if (n == WIFI_SCAN_FAILED) {
        DEBUG_PRINTLN("[WIFI_MGR] Scan failed!");
        return 0;
    }
    return n;  // Number of networks found
}

void wifiScanDelete() {
    WiFi.scanDelete();
    DEBUG_PRINTLN("[WIFI_MGR] Scan results deleted");
}

int wifiGetNetworkCount() {
    return wifiScanComplete();
}

WiFiNetwork wifiGetNetwork(int index) {
    WiFiNetwork network;
    
    if (index < 0 || index >= WiFi.scanComplete()) {
        network.ssid = "";
        network.rssi = -100;
        network.isSecured = false;
        network.authMode = WIFI_AUTH_OPEN;
        network.channel = 0;
        return network;
    }
    
    network.ssid = WiFi.SSID(index);
    network.rssi = WiFi.RSSI(index);
    network.authMode = WiFi.encryptionType(index);
    network.isSecured = (network.authMode != WIFI_AUTH_OPEN);
    network.channel = WiFi.channel(index);
    
    return network;
}

void wifiGetNetworksSorted(WiFiNetwork* networks, int maxCount, int& count) {
    int n = wifiGetNetworkCount();
    if (n <= 0) {
        count = 0;
        return;
    }
    
    // Get all networks
    count = (n < maxCount) ? n : maxCount;
    
    for (int i = 0; i < count; i++) {
        networks[i] = wifiGetNetwork(i);
    }
    
    // Bubble sort by RSSI (strongest first)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (networks[j].rssi < networks[j + 1].rssi) {
                WiFiNetwork temp = networks[j];
                networks[j] = networks[j + 1];
                networks[j + 1] = temp;
            }
        }
    }
}

// ===============================================
// CONNECTION MANAGEMENT
// ===============================================

bool wifiConnect(const char* ssid, const char* password, uint32_t timeoutMs) {
    DEBUG_PRINTF("[WIFI_MGR] Connecting to: %s\n", ssid);
    
    WiFi.disconnect();
    delay(100);
    
    WiFi.begin(ssid, password);
    
    unsigned long startTime = millis();
    
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - startTime > timeoutMs) {
            DEBUG_PRINTLN("[WIFI_MGR] Connection timeout!");
            WiFi.disconnect();
            return false;
        }
        delay(100);
    }
    
    DEBUG_PRINTLN("[WIFI_MGR] Connected successfully!");
    DEBUG_PRINTF("[WIFI_MGR] IP: %s\n", WiFi.localIP().toString().c_str());
    
    return true;
}

void wifiDisconnect() {
    DEBUG_PRINTLN("[WIFI_MGR] Disconnecting...");
    WiFi.disconnect();
    delay(100);
}

// ===============================================
// STATUS QUERIES
// ===============================================

bool wifiIsConnected() {
    return WiFi.status() == WL_CONNECTED;
}

String wifiGetStatusString() {
    switch (WiFi.status()) {
        case WL_IDLE_STATUS:
            return "Bezczynny";
        case WL_NO_SSID_AVAIL:
            return "Siec niedostepna";
        case WL_SCAN_COMPLETED:
            return "Skan zakończony";
        case WL_CONNECTED:
            return "Polaczony";
        case WL_CONNECT_FAILED:
            return "Blad polaczenia";
        case WL_CONNECTION_LOST:
            return "Utracono polaczenie";
        case WL_DISCONNECTED:
            return "Rozlaczony";
        default:
            return "Nieznany";
    }
}

String wifiGetIP() {
    if (wifiIsConnected()) {
        return WiFi.localIP().toString();
    }
    return "0.0.0.0";
}

String wifiGetSSID() {
    if (wifiIsConnected()) {
        return WiFi.SSID();
    }
    return "";
}

int32_t wifiGetRSSI() {
    if (wifiIsConnected()) {
        return WiFi.RSSI();
    }
    return -100;
}
