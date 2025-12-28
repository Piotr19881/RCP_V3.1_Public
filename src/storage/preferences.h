#ifndef PREFERENCES_H
#define PREFERENCES_H

#include <Arduino.h>

// Initialization
bool storageInit();
void storageEnd();
bool storageIsInitialized();

// WiFi credentials
bool storageSaveWiFiCredentials(const String& ssid, const String& password);
String storageGetWiFiSSID();
String storageGetWiFiPassword();
bool storageHasWiFiCredentials();
void storageClearWiFiCredentials();

// WiFi connection status
bool storageSaveWiFiStatus(int status);
int storageGetWiFiStatus();

// API Configuration
bool storageSetAPIUrl(const String& url);
String storageGetAPIUrl();
bool storageHasAPIUrl();

// Device settings
String storageGetDeviceID();
uint8_t storageGetBrightness();
void storageSetBrightness(uint8_t brightness);
uint32_t storageGetIdleTimeout();
void storageSetIdleTimeout(uint32_t timeout);

// Factory reset
void storageFactoryReset();

// Diagnostics
void storagePrintInfo();

// Generic storage
bool storageSetString(const char* key, const String& value);
String storageGetString(const char* key, const String& defaultValue = "");
bool storageSetInt(const char* key, int32_t value);
int32_t storageGetInt(const char* key, int32_t defaultValue = 0);

// Offline Mode Settings
bool storageSetOfflineMode(bool enabled);
bool storageGetOfflineMode();
void storageSetSyncPending(int count);
int storageGetSyncPending();
void storageSetLastSyncTime(unsigned long timestamp);
unsigned long storageGetLastSyncTime();

// Settings Menu Access
bool storageSetSettingsPIN(const String& pin);
String storageGetSettingsPIN();
bool storageHasSettingsPIN();

// Language
bool storageSetLanguage(int lang);
int storageGetLanguage();

#endif // PREFERENCES_H
