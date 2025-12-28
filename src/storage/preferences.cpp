#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

// ===============================================
// PREFERENCES INSTANCE
// ===============================================

Preferences preferences;
bool storageInitialized = false;

// ===============================================
// INITIALIZATION
// ===============================================

bool storageInit() {
    DEBUG_PRINTLN("[STORAGE] Initializing NVS...");
    
    if (!preferences.begin(NVS_NAMESPACE, false)) {
        DEBUG_PRINTLN("[STORAGE] ERROR: Failed to initialize preferences!");
        return false;
    }
    
    storageInitialized = true;
    
    // Check if device ID exists, if not generate one
    if (!preferences.isKey(NVS_KEY_DEVICE_ID)) {
        String deviceId = "RCP_" + String((uint32_t)ESP.getEfuseMac(), HEX);
        deviceId.toUpperCase();
        preferences.putString(NVS_KEY_DEVICE_ID, deviceId);
        DEBUG_PRINTF("[STORAGE] Generated device ID: %s\n", deviceId.c_str());
    }
    
    DEBUG_PRINTLN("[STORAGE] NVS initialized successfully");
    return true;
}

// ===============================================
// WIFI CREDENTIALS
// ===============================================

bool storageSaveWiFiCredentials(const String& ssid, const String& password) {
    if (!storageInitialized) return false;
    
    DEBUG_PRINTF("[STORAGE] Saving WiFi credentials: SSID='%s'\n", ssid.c_str());
    
    preferences.putString(NVS_KEY_WIFI_SSID, ssid);
    preferences.putString(NVS_KEY_WIFI_PASS, password);
    
    return true;
}

String storageGetWiFiSSID() {
    if (!storageInitialized) return "";
    return preferences.getString(NVS_KEY_WIFI_SSID, "");
}

String storageGetWiFiPassword() {
    if (!storageInitialized) return "";
    return preferences.getString(NVS_KEY_WIFI_PASS, "");
}

bool storageHasWiFiCredentials() {
    if (!storageInitialized) return false;
    String ssid = storageGetWiFiSSID();
    return (ssid.length() > 0);
}

void storageClearWiFiCredentials() {
    if (!storageInitialized) return;
    
    DEBUG_PRINTLN("[STORAGE] Clearing WiFi credentials");
    preferences.remove(NVS_KEY_WIFI_SSID);
    preferences.remove(NVS_KEY_WIFI_PASS);
}

bool storageSaveWiFiStatus(int status) {
    if (!storageInitialized) return false;
    
    DEBUG_PRINTF("[STORAGE] Saving WiFi status: %d\n", status);
    preferences.putInt(NVS_KEY_WIFI_STATUS, status);
    
    return true;
}

int storageGetWiFiStatus() {
    if (!storageInitialized) return 0;  // WIFI_STATUS_UNKNOWN
    return preferences.getInt(NVS_KEY_WIFI_STATUS, 0);
}

// ===============================================
// API CONFIGURATION
// ===============================================

bool storageSetAPIUrl(const String& url) {
    if (!storageInitialized) return false;
    DEBUG_PRINTF("[STORAGE] API URL set to: %s\n", url.c_str());
    return preferences.putString("api_url", url);
}

String storageGetAPIUrl() {
    if (!storageInitialized) return "";
    // Default API URL
    return preferences.getString("api_url", "www.promirbud.eu/faktury/api.php");
}

bool storageHasAPIUrl() {
    if (!storageInitialized) return false;
    return preferences.isKey("api_url");
}

// ===============================================
// DEVICE SETTINGS
// ===============================================

String storageGetDeviceID() {
    if (!storageInitialized) return "";
    return preferences.getString(NVS_KEY_DEVICE_ID, "");
}

uint8_t storageGetBrightness() {
    if (!storageInitialized) return 200;
    return preferences.getUChar(NVS_KEY_BRIGHTNESS, 200);
}

void storageSetBrightness(uint8_t brightness) {
    if (!storageInitialized) return;
    preferences.putUChar(NVS_KEY_BRIGHTNESS, brightness);
}

uint32_t storageGetIdleTimeout() {
    if (!storageInitialized) return TIMEOUT_IDLE_DIM;
    return preferences.getUInt(NVS_KEY_TIMEOUT_IDLE, TIMEOUT_IDLE_DIM);
}

void storageSetIdleTimeout(uint32_t timeout) {
    if (!storageInitialized) return;
    preferences.putUInt(NVS_KEY_TIMEOUT_IDLE, timeout);
}

// ===============================================
// FACTORY RESET
// ===============================================

void storageFactoryReset() {
    if (!storageInitialized) return;
    
    DEBUG_PRINTLN("[STORAGE] *** FACTORY RESET ***");
    DEBUG_PRINTLN("[STORAGE] Clearing all preferences...");
    
    preferences.clear();
    
    DEBUG_PRINTLN("[STORAGE] Factory reset complete. Restarting...");
    delay(1000);
    ESP.restart();
}

// ===============================================
// DIAGNOSTICS
// ===============================================

void storagePrintInfo() {
    if (!storageInitialized) return;
    
    DEBUG_PRINTLN("[STORAGE] === Storage Info ===");
    DEBUG_PRINTF("[STORAGE] Device ID: %s\n", storageGetDeviceID().c_str());
    DEBUG_PRINTF("[STORAGE] WiFi SSID: %s\n", storageGetWiFiSSID().c_str());
    DEBUG_PRINTF("[STORAGE] Has credentials: %s\n", 
                 storageHasWiFiCredentials() ? "YES" : "NO");
    DEBUG_PRINTF("[STORAGE] Brightness: %d\n", storageGetBrightness());
    DEBUG_PRINTF("[STORAGE] Idle timeout: %lu ms\n", storageGetIdleTimeout());
}

// ===============================================
// ADVANCED
// ===============================================

void storageEnd() {
    if (storageInitialized) {
        preferences.end();
        storageInitialized = false;
    }
}

bool storageIsInitialized() {
    return storageInitialized;
}

// Generic key-value storage
bool storageSetString(const char* key, const String& value) {
    if (!storageInitialized) return false;
    return preferences.putString(key, value) > 0;
}

String storageGetString(const char* key, const String& defaultValue) {
    if (!storageInitialized) return defaultValue;
    return preferences.getString(key, defaultValue);
}

bool storageSetInt(const char* key, int32_t value) {
    if (!storageInitialized) return false;
    return preferences.putInt(key, value) > 0;
}

int32_t storageGetInt(const char* key, int32_t defaultValue) {
    if (!storageInitialized) return defaultValue;
    return preferences.getInt(key, defaultValue);
}

// ===============================================
// OFFLINE MODE SETTINGS
// ===============================================

#define NVS_KEY_OFFLINE_MODE     "offline_mode"
#define NVS_KEY_SYNC_PENDING     "sync_pending"
#define NVS_KEY_LAST_SYNC        "last_sync"

bool storageSetOfflineMode(bool enabled) {
    if (!storageInitialized) return false;
    DEBUG_PRINTF("[STORAGE] Offline mode set to: %d\n", enabled);
    return preferences.putBool(NVS_KEY_OFFLINE_MODE, enabled);
}

bool storageGetOfflineMode() {
    if (!storageInitialized) return false;
    return preferences.getBool(NVS_KEY_OFFLINE_MODE, false);  // Default: online
}

void storageSetSyncPending(int count) {
    if (!storageInitialized) return;
    preferences.putInt(NVS_KEY_SYNC_PENDING, count);
}

int storageGetSyncPending() {
    if (!storageInitialized) return 0;
    return preferences.getInt(NVS_KEY_SYNC_PENDING, 0);
}

void storageSetLastSyncTime(unsigned long timestamp) {
    if (!storageInitialized) return;
    preferences.putULong(NVS_KEY_LAST_SYNC, timestamp);
}

unsigned long storageGetLastSyncTime() {
    if (!storageInitialized) return 0;
    return preferences.getULong(NVS_KEY_LAST_SYNC, 0);
}

// ===============================================
// SETTINGS MENU ACCESS
// ===============================================

#define NVS_KEY_SETTINGS_PIN     "settings_pin"
#define DEFAULT_SETTINGS_PIN     "00000000000"  // 11 zer

bool storageSetSettingsPIN(const String& pin) {
    if (!storageInitialized) return false;
    if (pin.length() != 11) {
        DEBUG_PRINTLN("[STORAGE] ERROR: Settings PIN must be 11 digits");
        return false;
    }
    DEBUG_PRINTF("[STORAGE] Settings PIN changed\n");
    return preferences.putString(NVS_KEY_SETTINGS_PIN, pin) > 0;
}

String storageGetSettingsPIN() {
    if (!storageInitialized) return DEFAULT_SETTINGS_PIN;
    return preferences.getString(NVS_KEY_SETTINGS_PIN, DEFAULT_SETTINGS_PIN);
}

bool storageHasSettingsPIN() {
    if (!storageInitialized) return false;
    return preferences.isKey(NVS_KEY_SETTINGS_PIN);
}

// ===============================================
// LANGUAGE
// ===============================================

bool storageSetLanguage(int lang) {
    if (!storageInitialized) return false;
    DEBUG_PRINTF("[STORAGE] Language set to: %d\n", lang);
    return preferences.putInt("language", lang);
}

int storageGetLanguage() {
    if (!storageInitialized) return 0;  // Default: Polish
    return preferences.getInt("language", 0);
}
