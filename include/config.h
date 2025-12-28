#ifndef CONFIG_H
#define CONFIG_H

// Optional private overrides (not tracked in git). Create config_private.h with real secrets.
#ifdef __has_include
#  if __has_include("config_private.h")
#    include "config_private.h"
#  endif
#endif

// ===============================================
// HARDWARE PIN DEFINITIONS - BUNKER MODE
// ===============================================

// Camera Enable (set to 0 to disable camera during development)
#define CONFIG_ENABLE_CAMERA     1    // Set to 1 when camera is connected
#define CONFIG_CAMERA_TIMEOUT_MS 5000 // Timeout for camera init

// SPI Bus (Shared)
#define SPI_SCK      39
#define SPI_MOSI     40
#define SPI_MISO     41

// TFT Display (ILI9341)
#define TFT_CS       42
#define TFT_DC       43
#define TFT_RST      44
#define TFT_ROTATION 0          // 0=portrait, 1=landscape, 2=portrait flipped, 3=landscape flipped
#define TFT_SPI_FREQ 40000000   // 40 MHz

// Touch Screen (XPT2046)
#define TOUCH_CS     21
#define TOUCH_IRQ    -1  // Not connected

// RFID Reader (RC522)
#define RF_SDA       1
#define RF_RST       -1  // Tied to 3.3V

// Buzzer (active buzzer recommended)
// Safe GPIO on ESP32-S3-DevKitC-1 not used elsewhere
#define BUZZER_PIN   2

// SD Card (SD_MMC 4-bit mode for offline mode)
#define SD_MMC_CMD      14
#define SD_MMC_CLK      48
#define SD_MMC_D0       47
#define SD_MMC_D1       45
#define SD_MMC_D2       46
#define SD_MMC_D3       3

// SD Card Configuration
#define SD_MOUNT_POINT  "/sdcard"
#define SD_MAX_FILES    5

// Camera (OV2640 - ESP32S3_EYE Pinout)
// Based on standard ESP32-S3-EYE configuration
#define CAM_PWDN     -1  // Power down
#define CAM_RESET    -1  // Reset
#define CAM_XCLK     15  // XCLK
#define CAM_SIOD     4   // SDA
#define CAM_SIOC     5   // SCL

#define CAM_D7       16  // Y9
#define CAM_D6       17  // Y8
#define CAM_D5       18  // Y7
#define CAM_D4       12  // Y6
#define CAM_D3       10  // Y5
#define CAM_D2       8   // Y4
#define CAM_D1       9   // Y3
#define CAM_D0       11  // Y2

#define CAM_VSYNC    6   // VSYNC
#define CAM_HSYNC    7   // HREF
#define CAM_PCLK     13  // PCLK

// ===============================================
// NETWORK CONFIGURATION
// ===============================================

// WiFi Settings
#define WIFI_TIMEOUT_MS          10000
#define WIFI_RETRY_DELAY_MS      2000
#define WIFI_MAX_RETRIES         3
#define WIFI_RECONNECT_INTERVAL_MS   5000   // Auto-reconnect check interval
#define WIFI_MAX_RECONNECT_ATTEMPTS  3      // Max auto-reconnect tries before giving up

// FTP Configuration (override in config_private.h for secrets)
#ifndef FTP_HOST
#define FTP_HOST                 "serwer2561389.home.pl"
#endif
#ifndef FTP_USER
#define FTP_USER                 "<set_in_config_private.h>"
#endif
#ifndef FTP_PASS
#define FTP_PASS                 "<set_in_config_private.h>"
#endif
#ifndef FTP_PORT
#define FTP_PORT                 21
#endif
#ifndef FTP_TIMEOUT
#define FTP_TIMEOUT              30
#endif
#ifndef FTP_PATH
#define FTP_PATH                 "faktury/RCP"  // Ścieżka relatywna względem root FTP
#endif

// API Configuration (host/public path nie jest sekretem, ale można nadpisać)
#ifndef API_URL
#define API_URL                  "http://www.promirbud.eu/faktury/api.php"
#endif
#ifndef API_TIMEOUT_MS
#define API_TIMEOUT_MS           3000   // Reduced from 5000 for faster response
#endif
#ifndef API_MAX_RETRIES
#define API_MAX_RETRIES          2      // Reduced from 3 to avoid long delays
#endif
#ifndef API_RETRY_DELAY_MS
#define API_RETRY_DELAY_MS       500    // Reduced from 1000 for faster retry
#endif

// Timeouts (milliseconds)
#define TIMEOUT_CONNECTION_DISPLAY   10000  // Show "Connected" for 10s
#define TIMEOUT_PIN_ENTRY           15000  // PIN entry timeout
#define TIMEOUT_KEYBOARD            30000  // Keyboard timeout
#define TIMEOUT_RESULT_DISPLAY       2000  // Show result briefly (faster powrot do idle)
#define TIMEOUT_IDLE_DIM            30000  // Dim screen after 30s
#define TIMEOUT_FACTORY_RESET        5000  // Hold touch for 5s to reset
#define TIMEOUT_PROCESSING           8000  // Max time for API call (reduced from 15s for faster response)

// RFID Settings
#define RFID_DEBOUNCE_MS            1500   // Prevent same card within 1.5 seconds
#define RFID_CACHE_SIZE             8      // Remember last 8 UIDs to prevent duplicates

// Touch Calibration (adjust for your display)
#define TS_MINX                  300
#define TS_MINY                  300
#define TS_MAXX                  3800
#define TS_MAXY                  3800

// Debounce
#define TOUCH_DEBOUNCE_MS        50
#define BUTTON_DEBOUNCE_MS       200

// RFID Polling
#define RFID_POLL_INTERVAL_MS    100

// ===============================================
// STORAGE KEYS (NVS/Preferences)
// ===============================================

#define NVS_NAMESPACE            "rcp_config"
#define NVS_KEY_WIFI_SSID        "wifi_ssid"
#define NVS_KEY_WIFI_PASS        "wifi_pass"
#define NVS_KEY_WIFI_STATUS      "wifi_status"
#define NVS_KEY_DEVICE_ID        "device_id"
#define NVS_KEY_BRIGHTNESS       "brightness"
#define NVS_KEY_TIMEOUT_IDLE     "timeout_idle"

// ===============================================
// VALIDATION LIMITS
// ===============================================

#define WIFI_PASSWORD_MAX_LEN    63
#define WIFI_SSID_MAX_LEN        32
#define PIN_CODE_LENGTH          11
#define MAX_WIFI_NETWORKS        20

// ===============================================
// DEBUG SETTINGS
// ===============================================

#define DEBUG_SERIAL             true
#define SERIAL_BAUD_RATE         115200

#if DEBUG_SERIAL
  #define DEBUG_PRINT(x)         Serial.print(x)
  #define DEBUG_PRINTLN(x)       Serial.println(x)
  #define DEBUG_PRINTF(...)      Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

#endif // CONFIG_H
