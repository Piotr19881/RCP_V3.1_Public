#include <Arduino.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include "config.h"
#include "states.h"
#include "ui_theme.h"
#include "hardware/display.h"
#include "hardware/touch.h"
#include "hardware/rfid.h"
#include "hardware/camera.h"
#include "storage/preferences.h"
#include "network/wifi_manager.h"
#include "network/ftp_client.h"
#include "network/api_client.h"
#include "ui/screen_wifi_list.h"
#include "ui/screen_keyboard.h"
#include "ui/screen_pin.h"

// ===============================================
// FORWARD DECLARATIONS
// ===============================================

void initHardware();
void runTouchCalibration();
void updateStateMachine();

// State handlers
void handleStateBoot();
void handleStateWiFiConnecting();
void handleStateWiFiList();
void handleStateWiFiKeyboard();
void handleStateWiFiError();
void handleStateConnected();
void handleStateIdle();
void handleStatePinEntry();
void handleStateProcessing();
void handleStateResultSuccess();
void handleStateResultError();

// Background processing worker (async FTP + API)
void ensureProcessingWorker();
bool enqueueProcessingJob(const AuthData& auth, uint8_t* photoCopy, size_t photoSize, const String& filename, bool hasPhoto);
void processingWorkerTask(void* param);
uint8_t* copyPhotoBuffer(uint8_t* src, size_t size);
void apiRequestTask(void* param);

// Helpers
String sanitizePolish(const String& input);
String clipTextToWidth(String text, uint8_t size, uint16_t maxWidth);

// ===============================================
// GLOBAL CONTEXT
// ===============================================

SystemContext g_ctx;
static volatile bool g_processingDone = false;
static volatile bool g_processingSuccess = false;
static APIResponse g_processingResponse;

// ===============================================
// HELPER FUNCTIONS
// ===============================================

String sanitizePolish(const String& input) {
    String out = "";
    size_t i = 0;
    size_t len = input.length();
    while (i < len) {
        uint8_t c = input[i];
        if (c < 0x80) {
            out += (char)c;
            i++;
            continue;
        }
        if (i + 1 < len) {
            uint8_t d = input[i + 1];
            // Map common Polish UTF-8 sequences to ASCII equivalents
            if (c == 0xC4) {
                switch (d) {
                    case 0x84: out += 'A'; break; // Ą
                    case 0x85: out += 'a'; break; // ą
                    case 0x86: out += 'C'; break; // Ć
                    case 0x87: out += 'c'; break; // ć
                    case 0x98: out += 'E'; break; // Ę
                    case 0x99: out += 'e'; break; // ę
                    default: break;
                }
                i += 2;
                continue;
            }
            if (c == 0xC5) {
                switch (d) {
                    case 0x81: out += 'L'; break; // Ł
                    case 0x82: out += 'l'; break; // ł
                    case 0x83: out += 'N'; break; // Ń
                    case 0x84: out += 'n'; break; // ń
                    case 0x9A: out += 'S'; break; // Ś
                    case 0x9B: out += 's'; break; // ś
                    case 0xB9: out += 'Z'; break; // Ź
                    case 0xBA: out += 'z'; break; // ź
                    case 0xBB: out += 'Z'; break; // Ż
                    case 0xBC: out += 'z'; break; // ż
                    default: break;
                }
                i += 2;
                continue;
            }
            if (c == 0xC3) {
                if (d == 0x93) { out += 'O'; i += 2; continue; } // Ó
                if (d == 0xB3) { out += 'o'; i += 2; continue; } // ó
            }
        }
        // Skip unsupported multibyte sequences
        i++;
    }
    return out;
}

String clipTextToWidth(String text, uint8_t size, uint16_t maxWidth) {
    while (TEXT_WIDTH(text, size) > maxWidth && text.length() > 3) {
        text.remove(text.length() - 1);
    }
    return text;
}

// ===============================================
// BUZZER HELPERS
// ===============================================

inline void buzzerInit() {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
}

inline void buzzerOn() { digitalWrite(BUZZER_PIN, HIGH); }
inline void buzzerOff() { digitalWrite(BUZZER_PIN, LOW); }

void buzzerBeepPattern(int count, int onMs, int offMs) {
    for (int i = 0; i < count; i++) {
        buzzerOn();
        delay(onMs);
        buzzerOff();
        if (offMs > 0 && i != count - 1) delay(offMs);
    }
}

// ===============================================
// API TASK (ASYNC AUTH)
// ===============================================

void apiRequestTask(void* param) {
    // Stack monitoring - log at start
    UBaseType_t stackStart = uxTaskGetStackHighWaterMark(nullptr);
    DEBUG_PRINTF("[API_TASK] Stack free at start: %u words (%u bytes)\n", 
                 stackStart, stackStart * sizeof(StackType_t));
    
    AuthData auth = *(AuthData*)param;
    delete (AuthData*)param;
    
    APIResponse resp;
    bool ok = apiSendAuth(auth, resp);
    if (!ok && resp.message.isEmpty()) {
        resp.message = apiGetLastError();
    }
    
    g_processingResponse = resp;
    g_processingSuccess = ok && resp.success;
    g_processingDone = true;
    
    // Stack monitoring - log before exit (minimum free space during execution)
    UBaseType_t stackEnd = uxTaskGetStackHighWaterMark(nullptr);
    DEBUG_PRINTF("[API_TASK] Stack watermark at end: %u words (%u bytes)\n", 
                 stackEnd, stackEnd * sizeof(StackType_t));
    
    vTaskDelete(nullptr);
}

struct ProcessingJob {
    AuthData auth;
    String filename;
    uint8_t* photo;
    size_t photoSize;
    bool hasPhoto;
};

static QueueHandle_t g_processingQueue = nullptr;
static TaskHandle_t g_processingTaskHandle = nullptr;

// ===============================================
// BACKGROUND WORKER HELPERS
// ===============================================

void ensureProcessingWorker() {
    if (g_processingQueue == nullptr) {
        g_processingQueue = xQueueCreate(2, sizeof(ProcessingJob*));
        if (g_processingQueue == nullptr) {
            DEBUG_PRINTLN("[WORKER] Queue creation failed");
            return;
        }
    }

    if (g_processingTaskHandle == nullptr) {
        BaseType_t res = xTaskCreatePinnedToCore(
            processingWorkerTask,
            "procWorker",
            8192,
            nullptr,
            1,
            &g_processingTaskHandle,
            1
        );

        if (res != pdPASS) {
            DEBUG_PRINTLN("[WORKER] Task creation failed");
            g_processingTaskHandle = nullptr;
        }
    }
}

uint8_t* copyPhotoBuffer(uint8_t* src, size_t size) {
    if (src == nullptr || size == 0) {
        return nullptr;
    }

    // Prefer PSRAM when available
    uint8_t* dst = nullptr;
    if (psramFound()) {
        dst = static_cast<uint8_t*>(ps_malloc(size));
    }
    if (dst == nullptr) {
        dst = static_cast<uint8_t*>(malloc(size));
    }

    if (dst) {
        memcpy(dst, src, size);
    }
    return dst;
}

bool enqueueProcessingJob(const AuthData& auth, uint8_t* photoCopy, size_t photoSize, const String& filename, bool hasPhoto) {
    ensureProcessingWorker();
    if (g_processingQueue == nullptr) {
        return false;
    }

    ProcessingJob* job = new ProcessingJob();
    job->auth = auth;
    job->filename = filename;
    job->photo = photoCopy;
    job->photoSize = photoSize;
    job->hasPhoto = hasPhoto;

    if (xQueueSend(g_processingQueue, &job, 0) != pdTRUE) {
        delete job;
        return false;
    }
    return true;
}

void processingWorkerTask(void* param) {
    (void)param;
    for (;;) {
        ProcessingJob* job = nullptr;
        if (xQueueReceive(g_processingQueue, &job, portMAX_DELAY) == pdTRUE && job != nullptr) {
            bool ftpUploaded = false;

            if (job->hasPhoto && job->photo != nullptr) {
                ftpUploaded = ftpUploadPhoto(job->photo, job->photoSize, job->filename.c_str());
                if (!ftpUploaded) {
                    DEBUG_PRINTF("[WORKER] FTP failed: %s\n", ftpGetLastError().c_str());
                }
            }

            if (job->photo != nullptr) {
                free(job->photo);
                job->photo = nullptr;
            }

            AuthData authToSend = job->auth;
            if (ftpUploaded) {
                authToSend.filename = job->filename;
            } else {
                authToSend.filename = "";
            }

            APIResponse resp;
            bool apiOk = apiSendAuth(authToSend, resp);
            if (!apiOk) {
                DEBUG_PRINTF("[WORKER] API error: %s\n", apiGetLastError().c_str());
            } else {
                DEBUG_PRINTF("[WORKER] API status: %s (%d)\n", resp.success ? "success" : "denied", resp.code);
            }

            delete job;
        }
    }
}

// ===============================================
// SETUP
// ===============================================

void setup() {
    // Initialize USB CDC Serial (for ESP32-S3-USB-OTG)
    Serial.begin(SERIAL_BAUD_RATE);
    delay(2000);  // Wait for USB CDC to initialize
    
    // Force output to USB CDC
    Serial.setDebugOutput(true);
    
    DEBUG_PRINTLN("\n\n=================================");
    DEBUG_PRINTLN("    RCP System Starting...");
    DEBUG_PRINTLN("=================================\n");
    
    if (psramFound()) {
        DEBUG_PRINTLN("✓ PSRAM OK");
        DEBUG_PRINTF("Size: %.2f MB\n", ESP.getPsramSize() / 1024.0 / 1024.0);
    } else {
        DEBUG_PRINTLN("✗ PSRAM NOT FOUND!");
    }
    
    // Initialize hardware
    initHardware();
    
    // Prepare background processing worker (async FTP + API)
    ensureProcessingWorker();
    
    // Optional touch calibration (touch screen to start, or wait 3s to skip)
    displayClear(COLOR_BG_DARK);
    displayPrintCentered("KALIBRACJA DOTYKU", 80, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    displayPrintCentered("Dotknij ekran aby", 110, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
    displayPrintCentered("uruchomic kalibracje", 130, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
    displayPrintCentered("lub czekaj 3 sekundy...", 160, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
    
    unsigned long calWaitStart = millis();
    bool runCalibration = false;
    
    while (millis() - calWaitStart < 3000) {
        touchUpdate();
        if (touchWasTouched()) {
            runCalibration = true;
            break;
        }
        delay(10);
    }
    
    if (runCalibration) {
        runTouchCalibration();
    }
    
    // Start with BOOT state
    g_ctx.changeState(STATE_BOOT);
}

// ===============================================
// MAIN LOOP
// ===============================================

void loop() {
    // Update hardware inputs
    touchUpdate();
    
    // Update state machine
    updateStateMachine();
    
    // Small delay to prevent watchdog
    delay(10);
}

// ===============================================
// HARDWARE INITIALIZATION
// ===============================================

void initHardware() {
    DEBUG_PRINTLN("[INIT] Starting hardware initialization...");
    
    // Initialize display
    if (!displayInit()) {
        DEBUG_PRINTLN("[INIT] ERROR: Display init failed!");
        while(1) delay(100);
    }

    // Initialize buzzer
    buzzerInit();
    
    // Wait for display to be ready
    delay(200);
    
    displayClear(COLOR_BG_DARK);
    delay(50);
    
    displayPrintCentered("RCP System", 80, FONT_SIZE_LARGE, COLOR_TEXT_WHITE);
    delay(50);
    
    displayPrintCentered("Inicjalizacja...", 120, FONT_SIZE_NORMAL, COLOR_TEXT_GRAY);
    
    // Initialize touch
    if (!touchInit()) {
        DEBUG_PRINTLN("[INIT] ERROR: Touch init failed!");
        displayPrintCentered("BLAD DOTYKU!", 160, FONT_SIZE_NORMAL, COLOR_ACCENT_RED);
        while(1) delay(100);
    }
    
    // Initialize RFID
    if (!rfidInit()) {
        DEBUG_PRINTLN("[INIT] WARNING: RFID init failed!");
        displayPrintCentered("BLAD RFID!", 160, FONT_SIZE_NORMAL, COLOR_ACCENT_YELLOW);
        delay(2000);
    }
    
    // Initialize Camera
    displayClear(COLOR_BG_DARK);
    displayPrintCentered("RCP System", 80, FONT_SIZE_LARGE, COLOR_TEXT_WHITE);
    displayPrintCentered("Inicjalizacja kamery...", 120, FONT_SIZE_NORMAL, COLOR_TEXT_GRAY);
    
    if (!cameraInit()) {
        DEBUG_PRINTLN("[INIT] WARNING: Camera init failed!");
        displayPrintCentered("BLAD KAMERY!", 160, FONT_SIZE_NORMAL, COLOR_ACCENT_YELLOW);
        displayPrintCentered("System kontynuuje bez kamery", 190, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        delay(2000);
    } else {
        displayPrintCentered("Kamera OK", 160, FONT_SIZE_NORMAL, COLOR_ACCENT_GREEN);
        delay(500);
    }
    
    // Initialize FTP
    ftpInit();
    apiInit();
    
    // Initialize storage (NVS)
    if (!storageInit()) {
        DEBUG_PRINTLN("[INIT] ERROR: Storage init failed!");
        displayPrintCentered("BLAD PAMIECI!", 160, FONT_SIZE_NORMAL, COLOR_ACCENT_RED);
        while(1) delay(100);
    }
    
    // Print storage info
    storagePrintInfo();
    
    DEBUG_PRINTLN("[INIT] Hardware initialization complete\n");
    delay(1000);
}

// ===============================================
// TOUCH CALIBRATION
// ===============================================

void runTouchCalibration() {
    DEBUG_PRINTLN("[CALIBRATION] Starting touch calibration...");
    
    displayClear(COLOR_BG_DARK);
    displayDrawHeader("KALIBRACJA DOTYKU");
    
    displayPrintCentered("Dotknij kresek", 80, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    displayPrintCentered("w rogach ekranu", 105, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    
    delay(2000);
    
    int16_t calPoints[4][2]; // [point][x,y]
    const int crossSize = 20;
    
    // Define calibration points (corners)
    int16_t screenPoints[4][2] = {
        {20, 20},              // Top-left
        {SCREEN_WIDTH-20, 20}, // Top-right
        {20, SCREEN_HEIGHT-20},// Bottom-left
        {SCREEN_WIDTH-20, SCREEN_HEIGHT-20} // Bottom-right
    };
    
    // Collect touch points
    for (int i = 0; i < 4; i++) {
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("KALIBRACJA DOTYKU");
        
        // Draw crosshair
        int16_t cx = screenPoints[i][0];
        int16_t cy = screenPoints[i][1];
        
        displayDrawLine(cx - crossSize, cy, cx + crossSize, cy, COLOR_ACCENT_RED);
        displayDrawLine(cx, cy - crossSize, cx, cy + crossSize, COLOR_ACCENT_RED);
        displayFillRoundRect(cx - 3, cy - 3, 6, 6, 3, COLOR_ACCENT_RED);
        
        displayPrintCentered("Dotknij czerwonej kreske", 200, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        // Wait for touch
        bool touched = false;
        unsigned long touchStartTime = 0;
        
        while (!touched) {
            delay(10);
            
            if (ts.tirqTouched() && ts.touched()) {
                TS_Point p = ts.getPoint();
                
                if (touchStartTime == 0) {
                    touchStartTime = millis();
                    calPoints[i][0] = p.x;
                    calPoints[i][1] = p.y;
                } else if (millis() - touchStartTime > 100) {
                    // Average multiple samples
                    calPoints[i][0] = (calPoints[i][0] + p.x) / 2;
                    calPoints[i][1] = (calPoints[i][1] + p.y) / 2;
                }
            } else if (touchStartTime > 0 && millis() - touchStartTime > 300) {
                // Touch released after sufficient time
                touched = true;
                DEBUG_PRINTF("[CAL] Point %d: raw(%d, %d) -> screen(%d, %d)\n",
                           i, calPoints[i][0], calPoints[i][1], cx, cy);
                
                // Show feedback
                displayFillRoundRect(cx - 5, cy - 5, 10, 10, 5, COLOR_ACCENT_GREEN);
                delay(300);
            }
        }
    }
    
    // Calculate calibration values
    int16_t minX = (calPoints[0][0] + calPoints[2][0]) / 2;
    int16_t maxX = (calPoints[1][0] + calPoints[3][0]) / 2;
    int16_t minY = (calPoints[0][1] + calPoints[1][1]) / 2;
    int16_t maxY = (calPoints[2][1] + calPoints[3][1]) / 2;
    
    // Apply calibration
    touchSetCalibration(minX, maxX, minY, maxY);
    
    DEBUG_PRINTF("[CAL] Calibration complete: X(%d-%d) Y(%d-%d)\n", minX, maxX, minY, maxY);
    
    // Show success
    displayClear(COLOR_BG_DARK);
    displayDrawHeader("KALIBRACJA DOTYKU");
    
    displayFillRoundRect(140, 80, 40, 40, 20, COLOR_ACCENT_GREEN);
    displaySetCursor(150, 92);
    displaySetTextSize(3);
    displaySetTextColor(COLOR_TEXT_WHITE);
    displayPrint("V");
    
    displayPrintCentered("Kalibracja zakonczona", 140, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    delay(2000);
}

// ===============================================
// STATE MACHINE UPDATE
// ===============================================

void updateStateMachine() {
    switch (g_ctx.currentState) {
        case STATE_BOOT:
            handleStateBoot();
            break;
            
        case STATE_WIFI_CONNECTING:
            handleStateWiFiConnecting();
            break;
            
        case STATE_WIFI_LIST:
            handleStateWiFiList();
            break;
            
        case STATE_WIFI_KEYBOARD:
            handleStateWiFiKeyboard();
            break;
            
        case STATE_WIFI_ERROR:
            handleStateWiFiError();
            break;
            
        case STATE_CONNECTED:
            handleStateConnected();
            break;
            
        case STATE_IDLE:
            handleStateIdle();
            break;
            
        case STATE_PIN_ENTRY:
            handleStatePinEntry();
            break;
            
        case STATE_PROCESSING:
            handleStateProcessing();
            break;
            
        case STATE_RESULT_SUCCESS:
            handleStateResultSuccess();
            break;
            
        case STATE_RESULT_ERROR:
            handleStateResultError();
            break;
            
        default:
            DEBUG_PRINTF("[ERROR] Unknown state: %d\n", g_ctx.currentState);
            g_ctx.changeState(STATE_BOOT);
            break;
    }
}

// ===============================================
// STATE HANDLERS - BOOT & WIFI
// ===============================================

void handleStateBoot() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[BOOT] Initializing system...");
        
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("SYSTEM RCP");
        displayPrintCentered("Sprawdzanie...", 100, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
        
        g_ctx.needsRedraw = false;
    }
    
    if (g_ctx.getStateElapsedTime() > 1000) {
        bool hasCredentials = storageHasWiFiCredentials();
        DEBUG_PRINTF("[BOOT] WiFi credentials check: %s\n", hasCredentials ? "FOUND" : "NOT FOUND");
        
        if (hasCredentials) {
            String ssid = storageGetWiFiSSID();
            String password = storageGetWiFiPassword();
            g_ctx.wifiConnectionStatus = (WiFiConnectionStatus)storageGetWiFiStatus();
            
            DEBUG_PRINTF("[BOOT] Saved network: %s (status: %d)\n", 
                         ssid.c_str(), g_ctx.wifiConnectionStatus);
            
            g_ctx.wifiSSID = ssid;
            g_ctx.wifiPassword = password;

            // Verify network is available before connecting
            wifiManagerInit();
            int found = wifiScanNetworks(false);
            bool visible = false;
            if (found > 0) {
                for (int i = 0; i < found; i++) {
                    if (WiFi.SSID(i) == ssid) {
                        visible = true;
                        break;
                    }
                }
            }
            
            if (visible) {
                displayClear(COLOR_BG_DARK);
                displayDrawHeader("SYSTEM RCP");
                displayPrintCentered("Znaleziono siec:", 90, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
                displayPrintCentered(ssid, 120, FONT_SIZE_NORMAL, COLOR_TEXT_HIGHLIGHT);
                delay(800);
                g_ctx.changeState(STATE_WIFI_CONNECTING);
            } else {
                DEBUG_PRINTLN("[BOOT] Saved network not visible, showing WiFi list...");
                g_ctx.changeState(STATE_WIFI_LIST);
            }
        } else {
            DEBUG_PRINTLN("[BOOT] No credentials, showing WiFi setup...");
            g_ctx.changeState(STATE_WIFI_LIST);
        }
    }
}

void handleStateWiFiConnecting() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[WIFI] Connecting to network...");
        
        String ssid = g_ctx.wifiSSID;
        String password = g_ctx.wifiPassword;
        DEBUG_PRINTF("[WIFI] SSID: %s, Password length: %d\n", ssid.c_str(), password.length());
        
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("LACZENIE WIFI");
        displayPrintCentered("Laczenie z siecia:", 90, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
        displayPrintCentered(ssid, 120, FONT_SIZE_NORMAL, COLOR_TEXT_HIGHLIGHT);
        displayPrintCentered("Prosze czekac...", 160, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), password.c_str());
        DEBUG_PRINTLN("[WIFI] Connection attempt started");
        
        g_ctx.needsRedraw = false;
    }
    
    // Check connection status
    if (WiFi.status() == WL_CONNECTED) {
        DEBUG_PRINTLN("[WIFI] Connected successfully!");
        DEBUG_PRINTF("[WIFI] IP: %s\n", WiFi.localIP().toString().c_str());
        
        // Persist credentials so reconnect after reboot works
        storageSaveWiFiCredentials(g_ctx.wifiSSID, g_ctx.wifiPassword);
        
        // Save successful connection status
        g_ctx.wifiConnectionStatus = WIFI_STATUS_OK;
        storageSaveWiFiStatus(WIFI_STATUS_OK);
        
        // Reset reconnect state on successful connection
        g_ctx.reconnectAttempts = 0;
        g_ctx.autoReconnectEnabled = true;
        
        g_ctx.changeState(STATE_CONNECTED);
        return;
    }
    
    // Check for timeout or failure
    if (g_ctx.isStateTimeout(WIFI_TIMEOUT_MS)) {
        wl_status_t status = WiFi.status();
        DEBUG_PRINTF("[WIFI] Connection timeout or failed (status: %d)\n", status);
        
        // Check if it's an authentication failure
        if (status == WL_CONNECT_FAILED || status == WL_NO_SSID_AVAIL) {
            g_ctx.wifiConnectionStatus = WIFI_STATUS_AUTH_FAILED;
            storageSaveWiFiStatus(WIFI_STATUS_AUTH_FAILED);
            DEBUG_PRINTLN("[WIFI] Authentication failed - saved status");
        }
        
        WiFi.disconnect();
        
        // Increment reconnect attempts
        g_ctx.reconnectAttempts++;
        DEBUG_PRINTF("[WIFI] Reconnect attempt %d/%d\n", g_ctx.reconnectAttempts, WIFI_MAX_RECONNECT_ATTEMPTS);
        
        // If too many failed attempts, disable auto-reconnect
        if (g_ctx.reconnectAttempts >= WIFI_MAX_RECONNECT_ATTEMPTS) {
            DEBUG_PRINTLN("[WIFI] Max reconnect attempts reached, disabling auto-reconnect");
            g_ctx.autoReconnectEnabled = false;
        }
        
        g_ctx.changeState(STATE_WIFI_ERROR);
    }
}

void handleStateWiFiList() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[WIFI] Displaying network list...");
        
        // Initialize async scan
        screenWiFiListInit();
        screenWiFiListDraw();
        
        g_ctx.needsRedraw = false;
    }
    
    // Update async scan status
    screenWiFiListUpdate();
    
    // Handle touch input
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        bool shouldConnect = screenWiFiListHandleTouch(x, y);
        
        if (shouldConnect) {
            String ssid = screenWiFiListGetSelectedSSID();
            bool isSecured = screenWiFiListIsSelectedSecured();
            
            // Reset reconnect attempts when user manually selects network
            g_ctx.reconnectAttempts = 0;
            g_ctx.autoReconnectEnabled = true;
            DEBUG_PRINTLN("[WIFI_LIST] Manual network selection - reset reconnect state");
            
            g_ctx.wifiSSID = ssid;
            
            // Check if this is saved network with OK status - auto-connect without password prompt
            if (ssid == storageGetWiFiSSID() && g_ctx.wifiConnectionStatus == WIFI_STATUS_OK) {
                // Saved network with successful last connection - use saved password
                DEBUG_PRINTLN("[WIFI_LIST] Auto-connecting to saved network (status OK)");
                g_ctx.wifiPassword = storageGetWiFiPassword();
                g_ctx.changeState(STATE_WIFI_CONNECTING);
            }
            // If auth failed or different network, require password entry
            else if (isSecured) {
                DEBUG_PRINTLN("[WIFI_LIST] Secured network - requesting password");
                g_ctx.changeState(STATE_WIFI_KEYBOARD);
            } else {
                // Open network
                g_ctx.wifiPassword = "";
                g_ctx.changeState(STATE_WIFI_CONNECTING);
            }
        }
    }
}

void handleStateWiFiKeyboard() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[KEYBOARD] Showing WiFi password entry...");
        
        // Initialize keyboard with SSID
        screenKeyboardInit(g_ctx.wifiSSID.c_str());
        screenKeyboardDraw();
        
        g_ctx.needsRedraw = false;
    }
    
    // Handle touch input
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        int result = screenKeyboardHandleTouch(x, y);
        
        if (result == 1) {
            // OK pressed - get password and connect
            g_ctx.wifiPassword = screenKeyboardGetPassword();
            DEBUG_PRINTF("[KEYBOARD] Password entered: %d chars\n", g_ctx.wifiPassword.length());
            screenKeyboardClear();
            g_ctx.changeState(STATE_WIFI_CONNECTING);
        } else if (result == -1) {
            // Cancel pressed - go back to list
            DEBUG_PRINTLN("[KEYBOARD] Cancelled");
            screenKeyboardClear();
            g_ctx.changeState(STATE_WIFI_LIST);
        }
    }
    
    // Timeout check
    if (g_ctx.isStateTimeout(TIMEOUT_KEYBOARD)) {
        DEBUG_PRINTLN("[KEYBOARD] Timeout, returning to list");
        screenKeyboardClear();
        g_ctx.changeState(STATE_WIFI_LIST);
    }
}

void handleStateWiFiError() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[WIFI] Displaying error...");
        
        displayClear(COLOR_BG_DARK);
        
        if (g_ctx.autoReconnectEnabled && storageHasWiFiCredentials()) {
            // Auto-reconnect mode - show "Próba ponownego połączenia..."
            displayDrawHeader("LACZENIE WiFi");
            displayPrintCentered("Nie udalo sie polaczyc", 70, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
            if (g_ctx.wifiSSID.length() > 0) {
                displayPrintCentered(g_ctx.wifiSSID, 95, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
            }
            displayPrintCentered("Proba ponownego polaczenia...", 125, FONT_SIZE_NORMAL, COLOR_ACCENT_BLUE);
            
            String attemptsText = "Proba " + String(g_ctx.reconnectAttempts) + "/" + String(WIFI_MAX_RECONNECT_ATTEMPTS);
            displayPrintCentered(attemptsText, 150, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
            
            // Button to manually choose network
            displayDrawButton(60, 190, 200, 40, "ZMIEN SIEC", COLOR_ACCENT_ORANGE, COLOR_TEXT_WHITE, false);
        } else {
            // Auto-reconnect disabled - show error and go to list
            displayDrawHeader("BLAD POLACZENIA");
            displayPrintCentered("Nie udalo sie polaczyc", 70, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
            displayPrintCentered("z siecia WiFi", 95, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
            
            if (g_ctx.wifiSSID.length() > 0) {
                displayPrintCentered(g_ctx.wifiSSID, 125, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
            }
            
            displayPrintCentered("Sprawdz haslo", 160, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
            displayDrawButton(60, 190, 200, 40, "WYBIERZ SIEC", COLOR_ACCENT_GREEN, COLOR_TEXT_WHITE, false);
        }
        
        g_ctx.needsRedraw = false;
        g_ctx.lastReconnectAttempt = millis();
    }
    
    // Auto-reconnect logic
    if (g_ctx.autoReconnectEnabled && storageHasWiFiCredentials()) {
        // Wait 5 seconds between reconnect attempts
        if (millis() - g_ctx.lastReconnectAttempt >= WIFI_RECONNECT_INTERVAL_MS) {
            DEBUG_PRINTLN("[WIFI_ERROR] Auto-reconnect: scanning for saved network...");
            
            // Quick scan - don't show hidden networks, faster
            int found = WiFi.scanNetworks(false, true);
            bool networkVisible = false;
            
            if (found > 0) {
                String savedSSID = g_ctx.wifiSSID;
                for (int i = 0; i < found; i++) {
                    if (WiFi.SSID(i) == savedSSID) {
                        networkVisible = true;
                        DEBUG_PRINTF("[WIFI_ERROR] Saved network '%s' found, attempting reconnect\n", savedSSID.c_str());
                        break;
                    }
                }
                WiFi.scanDelete(); // Free memory immediately
            }
            
            if (networkVisible) {
                // Try to reconnect
                g_ctx.changeState(STATE_WIFI_CONNECTING);
            } else {
                DEBUG_PRINTLN("[WIFI_ERROR] Saved network not visible, waiting...");
                g_ctx.lastReconnectAttempt = millis();
                
                // Update display with dot animation
                static int dotCount = 0;
                dotCount = (dotCount % 3) + 1;
                String dots = "";
                for (int i = 0; i < dotCount; i++) dots += ".";
                displayFillRect(0, 125, SCREEN_WIDTH, 20, COLOR_BG_DARK);
                displayPrintCentered("Proba ponownego polaczenia" + dots, 125, FONT_SIZE_NORMAL, COLOR_ACCENT_BLUE);
            }
        }
    }
    
    // Handle touch input
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        // "ZMIEN SIEC" or "WYBIERZ SIEC" button
        if (x >= 60 && x <= 260 && y >= 190 && y <= 230) {
            DEBUG_PRINTLN("[WIFI_ERROR] User chose to select network manually");
            // Reset reconnect state and go to network list
            g_ctx.reconnectAttempts = 0;
            g_ctx.autoReconnectEnabled = true;
            g_ctx.changeState(STATE_WIFI_LIST);
        }
    }
}

void handleStateConnected() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[CONNECTED] WiFi connected successfully!");
        
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("POLACZONO!");
        
        // Success icon (checkmark)
        displayFillRoundRect(140, 60, 40, 40, 20, COLOR_ACCENT_GREEN);
        displaySetCursor(150, 72);
        displaySetTextSize(3);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displayPrint("V");
        
        // Network info
        displayPrintCentered("Polaczono z siecia:", 115, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
        displayPrintCentered(g_ctx.wifiSSID, 140, FONT_SIZE_NORMAL, COLOR_TEXT_HIGHLIGHT);
        
        String ip = wifiGetIP();
        displayPrintCentered("IP: " + ip, 165, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
        
        displayPrintCentered("Ladowanie aplikacji...", 195, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        g_ctx.isConnected = true;
        g_ctx.needsRedraw = false;
    }
    
    // Display for 10 seconds then go to IDLE
    if (g_ctx.isStateTimeout(TIMEOUT_CONNECTION_DISPLAY)) {
        DEBUG_PRINTLN("[CONNECTED] Moving to idle state");
        g_ctx.changeState(STATE_IDLE);
    }
}

// ===============================================
// STATE HANDLERS - MAIN APPLICATION
// ===============================================

void handleStateIdle() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[IDLE] Waiting for card or touch...");
        
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("RCP PROMIR-BUD");

        // WiFi signal icon near header title
        int bars = getSignalBars(wifiGetRSSI());
        uint16_t barColor = g_ctx.isConnected ? COLOR_ACCENT_GREEN : COLOR_TEXT_GRAY;
        displayDrawWiFiIcon(SCREEN_WIDTH - 30, 8, bars, barColor);
        
        // WiFi status line (single row with SSID + IP)
        String ssid = g_ctx.isConnected ? wifiGetSSID() : "Brak";
        String ip = g_ctx.isConnected ? wifiGetIP() : "0.0.0.0";
        String statusLine = "WiFi: " + ssid + "  IP: " + ip;
        const int statusX = 10;
        const int statusY = 40;
        int maxWidth = SCREEN_WIDTH - 2 * statusX;
        while (TEXT_WIDTH(statusLine, FONT_SIZE_SMALL) > maxWidth && ssid.length() > 3) {
            ssid.remove(ssid.length() - 1);
            statusLine = "WiFi: " + ssid + "...  IP: " + ip;
        }
        displaySetTextWrap(false);
        displaySetCursor(statusX, statusY);
        displaySetTextSize(FONT_SIZE_SMALL);
        displaySetTextColor(g_ctx.isConnected ? COLOR_ACCENT_GREEN : COLOR_ACCENT_RED);
        displayPrint(statusLine.c_str());
        displaySetTextWrap(true);
        
        // Separator line under status row
        displayDrawLine(10, statusY + 10, SCREEN_WIDTH - 10, statusY + 10, COLOR_BORDER);
        
        // RFID Card section (top half)
        int cardW = SCREEN_WIDTH - 60; // centered card block
        int cardX = (SCREEN_WIDTH - cardW) / 2;
        const int cardH = 100;
        displayFillRoundRect(cardX, 50, cardW, cardH, 8, COLOR_BG_LIGHT);
        displayDrawRoundRect(cardX, 50, cardW, cardH, 8, COLOR_ACCENT_BLUE);
        
        // RFID text (centered, no extra frame)
        displaySetTextSize(FONT_SIZE_LARGE);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displayPrintCentered("Przyloz", 72, FONT_SIZE_LARGE, COLOR_TEXT_WHITE);
        displayPrintCentered("karte", 96, FONT_SIZE_LARGE, COLOR_TEXT_WHITE);
        
        // "lub" separator
        displayPrintCentered("- lub -", 165, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
        
        // PIN CODE button (bottom half)
        int pinBtnW = SCREEN_WIDTH - 60;
        int pinBtnX = (SCREEN_WIDTH - pinBtnW) / 2;
        displayFillRoundRect(pinBtnX, 185, pinBtnW, 55, 8, COLOR_BUTTON_BG);
        displayDrawRoundRect(pinBtnX, 185, pinBtnW, 55, 8, COLOR_ACCENT_GREEN);
        
        // PIN icon (keypad symbol)
        displayDrawRoundRect(pinBtnX + 12, 195, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(pinBtnX + 24, 195, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(pinBtnX + 36, 195, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(pinBtnX + 12, 207, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(pinBtnX + 24, 207, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(pinBtnX + 36, 207, 8, 8, 2, COLOR_TEXT_WHITE);
        
        // PIN button text - two lines
        displaySetCursor(pinBtnX + 70, 192);
        displaySetTextSize(FONT_SIZE_NORMAL);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displayPrint("Wprowadz");
        displaySetCursor(pinBtnX + 85, 210);
        displayPrint("KOD");
        
        // Footer hint (wrapped)
        displayPrintCentered("Dotknij aby wprowadzic", 245, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        displayPrintCentered("11-cyfrowy kod PIN", 260, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        g_ctx.needsRedraw = false;

        // Reset WiFi keepalive timer
        g_ctx.lastRFIDPoll = millis();
    }
    
    // Keepalive: check WiFi connectivity every 30s
    static unsigned long lastWifiCheck = 0;
    if (millis() - lastWifiCheck > 30000) {
        lastWifiCheck = millis();
        if (!wifiIsConnected()) {
            g_ctx.isConnected = false;
            g_ctx.changeState(STATE_WIFI_ERROR);
            return;
        }
    }

    // Poll RFID reader - Extended cache (8 UIDs) for duplicate prevention
    static String uidCache[RFID_CACHE_SIZE] = {""};
    static unsigned long uidCacheTimes[RFID_CACHE_SIZE] = {0};
    static int cacheIndex = 0;
    
    if (rfidPoll()) {
        String currentUID = rfidGetUID();
        
        // Extended cache: check if UID was scanned recently (last 8 UIDs within 1.5s)
        unsigned long now = millis();
        bool isDuplicate = false;
        
        for (int i = 0; i < RFID_CACHE_SIZE; i++) {
            if (uidCache[i] == currentUID && (now - uidCacheTimes[i] < RFID_DEBOUNCE_MS)) {
                isDuplicate = true;
                DEBUG_PRINTF("[IDLE] Duplicate UID from cache[%d], ignoring\n", i);
                break;
            }
        }
        
        if (isDuplicate) {
            return;
        }
        
        // Add to cache (circular buffer)
        uidCache[cacheIndex] = currentUID;
        uidCacheTimes[cacheIndex] = now;
        cacheIndex = (cacheIndex + 1) % RFID_CACHE_SIZE;
        
        DEBUG_PRINTF("[IDLE] New UID added to cache, index: %d\n", cacheIndex);
        
        g_ctx.authData.method = AUTH_RFID;
        g_ctx.authData.uid = currentUID;
        g_ctx.authData.timestamp = millis();
        DEBUG_PRINTF("[IDLE] RFID detected: %s\n", g_ctx.authData.uid.c_str());

        // Short beep on card read
        buzzerBeepPattern(1, 500, 0);

        // Verify network before sending
        if (!wifiIsConnected()) {
            g_ctx.isConnected = false;
            g_ctx.changeState(STATE_WIFI_ERROR);
            return;
        }
        
        // Display RFID code on screen - full width
        displayFillRoundRect(5, 45, SCREEN_WIDTH - 10, 80, 8, COLOR_ACCENT_GREEN);
        displayDrawRoundRect(5, 45, SCREEN_WIDTH - 10, 80, 8, COLOR_TEXT_WHITE);
        
        displaySetCursor(15, 55);
        displaySetTextSize(FONT_SIZE_NORMAL);
        displaySetTextColor(COLOR_TEXT_BLACK);
        displayPrint("Karta RFID:");
        
        // Display UID in readable font with black text on green background
        displaySetCursor(15, 80);
        displaySetTextSize(FONT_SIZE_NORMAL);
        displaySetTextColor(COLOR_TEXT_BLACK);
        
        // Split long UID into 2 lines if needed (over 18 chars for size 2)
        String uid = g_ctx.authData.uid;
        if (uid.length() > 18) {
            displayPrint(uid.substring(0, 18).c_str());
            displaySetCursor(15, 100);
            displayPrint(uid.substring(18).c_str());
        } else {
            displayPrint(uid.c_str());
        }
        
        g_ctx.needsRedraw = false;
    }
    
    // Show UID for 2 seconds before processing
    if (g_ctx.authData.method == AUTH_RFID && !g_ctx.authData.uid.isEmpty()) {
        if (g_ctx.getStateElapsedTime() > 2000) {
            g_ctx.changeState(STATE_PROCESSING);
            return;
        }
        return; // Wait for timeout
    }
    
    // Check touch on PIN CODE button
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        int pinBtnW = SCREEN_WIDTH - 60;
        int pinBtnX = (SCREEN_WIDTH - pinBtnW) / 2;
        if (x >= pinBtnX && x <= pinBtnX + pinBtnW && y >= 165 && y <= 220) {
            DEBUG_PRINTLN("[IDLE] PIN CODE button pressed");
            g_ctx.authData.reset();
            g_ctx.authData.method = AUTH_PIN;
            // Check WiFi before entering PIN flow
            if (!wifiIsConnected()) {
                g_ctx.isConnected = false;
                g_ctx.changeState(STATE_WIFI_ERROR);
            } else {
                g_ctx.changeState(STATE_PIN_ENTRY);
            }
        }
    }
}

void handleStatePinEntry() {
    // Ensure WiFi is available before allowing PIN entry
    if (!wifiIsConnected()) {
        g_ctx.isConnected = false;
        g_ctx.changeState(STATE_WIFI_ERROR);
        return;
    }

    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[PIN] Showing PIN entry...");
        
        // Initialize PIN data
        g_ctx.authData.pin = "";
        g_ctx.authData.method = AUTH_PIN;
        g_ctx.lastTouchTime = millis();  // Initialize interaction timer
        
        // Draw PIN entry screen
        screenPinDraw();
        
        // Show lock info if blocked
        if (millis() < g_ctx.pinLockUntil) {
            unsigned long remaining = (g_ctx.pinLockUntil - millis() + 999) / 1000;
            displayPrintCentered(String("Blokada ") + remaining + "s", SCREEN_HEIGHT - 30, FONT_SIZE_NORMAL, COLOR_ACCENT_RED);
        }
        
        g_ctx.needsRedraw = false;
    }
    
    // If locked, show countdown and ignore touches
    if (millis() < g_ctx.pinLockUntil) {
        static unsigned long lastUpdate = 0;
        if (millis() - lastUpdate > 500) {
            unsigned long remaining = (g_ctx.pinLockUntil - millis() + 999) / 1000;
            displayFillRect(0, SCREEN_HEIGHT - 40, SCREEN_WIDTH, 20, COLOR_BG_DARK);
            displayPrintCentered(String("Blokada ") + remaining + "s", SCREEN_HEIGHT - 30, FONT_SIZE_NORMAL, COLOR_ACCENT_RED);
            lastUpdate = millis();
        }
        return;
    }

    // Check for timeout (5 seconds of inactivity)
    if (millis() - g_ctx.lastTouchTime > 5000) {
        DEBUG_PRINTLN("[PIN] Timeout - returning to IDLE");
        g_ctx.changeState(STATE_IDLE);
        return;
    }
    
    // Handle touch input
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        screenPinHandleTouch(x, y);
    }
}

void handleStateProcessing() {
    static bool taskStarted = false;
    static unsigned long lastDotTime = 0;
    static int dotCount = 0;
    static unsigned long processingStartTime = 0;
    static TaskHandle_t currentApiTask = nullptr;
    
    if (g_ctx.needsRedraw) {
        displayClear(COLOR_BG_DARK);
        g_ctx.apiResponse.reset();
        g_ctx.isProcessing = true;
        g_processingDone = false;
        g_processingSuccess = false;
        taskStarted = false;
        dotCount = 0;
        lastDotTime = millis();
        processingStartTime = millis();
        
        // Cancel previous task if still running
        if (currentApiTask != nullptr) {
            DEBUG_PRINTLN("[PROCESSING] Canceling previous API task");
            vTaskDelete(currentApiTask);
            currentApiTask = nullptr;
        }

        // If WiFi dropped before processing, show error
        if (!wifiIsConnected()) {
            g_ctx.isConnected = false;
            g_ctx.changeState(STATE_WIFI_ERROR);
            return;
        }
        
        if (g_ctx.authData.method == AUTH_PIN) {
            displayPrintCentered("Sprawdzanie kodu", 80, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
            displayPrintCentered("/ - \\", 120, FONT_SIZE_NORMAL, COLOR_ACCENT_GREEN);
        } else {
            displayDrawHeader("WERYFIKACJA");
            displayPrintCentered("Rejestracja", 100, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
            displayPrintCentered(" ", 140, FONT_SIZE_NORMAL, COLOR_ACCENT_GREEN); // placeholder
        }
        g_ctx.needsRedraw = false;
    }

    // Start async API task once
    if (!taskStarted) {
        AuthData* authCopy = new AuthData(g_ctx.authData);
        if (xTaskCreate(apiRequestTask, "apiTask", 4096, authCopy, 1, &currentApiTask) == pdPASS) {
            taskStarted = true;
            DEBUG_PRINTLN("[PROCESSING] API task started");
        } else {
            delete authCopy;
            currentApiTask = nullptr;
            g_ctx.apiResponse.message = "Task create failed";
            g_ctx.isProcessing = false;
            g_ctx.changeState(STATE_RESULT_ERROR);
            return;
        }
    }

    // Check for timeout
    if (!g_processingDone && (millis() - processingStartTime > TIMEOUT_PROCESSING)) {
        DEBUG_PRINTLN("[PROCESSING] Timeout exceeded");
        g_ctx.apiResponse.message = "Timeout - brak odpowiedzi";
        g_ctx.apiResponse.success = false;
        g_ctx.isProcessing = false;
        g_ctx.changeState(STATE_RESULT_ERROR);
        return;
    }

    // Animate dots while waiting (RFID flow)
    if (!g_processingDone) {
        if (g_ctx.authData.method != AUTH_PIN && millis() - lastDotTime >= 200) {
            lastDotTime = millis();
            dotCount = (dotCount % 3) + 1;
            String dots = "";
            for (int i = 0; i < dotCount; i++) dots += ".";
            displayFillRect(0, 130, SCREEN_WIDTH, 20, COLOR_BG_DARK);
            displayPrintCentered(dots, 140, FONT_SIZE_NORMAL, COLOR_ACCENT_GREEN);
        }
        return;
    }

    // Task finished - use response
    g_ctx.apiResponse = g_processingResponse;
    g_ctx.isProcessing = false;
    currentApiTask = nullptr;

    bool success = g_processingSuccess;
    g_ctx.changeState(success ? STATE_RESULT_SUCCESS : STATE_RESULT_ERROR);
}

void handleStateResultSuccess() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[RESULT] Displaying minimal welcome...");

        displayClear(COLOR_BG_DARK);
        String typeUpper = g_ctx.apiResponse.type;
        typeUpper.toUpperCase();
        bool isExit = (typeUpper == "WYJSCIE");
           uint16_t headerColor = isExit ? COLOR_ACCENT_ORANGE : COLOR_ACCENT_GREEN;
           if (isExit) {
               displayPrintCentered("DO", SCREEN_HEIGHT / 2 - 40, FONT_SIZE_LARGE, headerColor);
               displayPrintCentered("WIDZENIA", SCREEN_HEIGHT / 2 - 10, FONT_SIZE_LARGE, headerColor);
           } else {
               displayPrintCentered("WITAJ", SCREEN_HEIGHT / 2 - 30, FONT_SIZE_XLARGE, headerColor);
           }

        String name = sanitizePolish(g_ctx.apiResponse.name);
        name = clipTextToWidth(name, FONT_SIZE_NORMAL, SCREEN_WIDTH - 20);
        int nameY = isExit ? (SCREEN_HEIGHT / 2 + 20) : (SCREEN_HEIGHT / 2 + 5);
        displayPrintCentered(name, nameY, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);

        // Success beep
        buzzerBeepPattern(1, 500, 0);

        // Reset PIN lock/attempts on success when method is PIN
        if (g_ctx.authData.method == AUTH_PIN) {
            g_ctx.pinFailCount = 0;
            g_ctx.pinLockUntil = 0;
        }

        g_ctx.needsRedraw = false;
    }
    
    // Display for 5 seconds then return to IDLE
    if (g_ctx.isStateTimeout(TIMEOUT_RESULT_DISPLAY)) {
        DEBUG_PRINTLN("[RESULT] Returning to idle");
        g_ctx.authData.reset();
        g_ctx.apiResponse.reset();
        g_ctx.changeState(STATE_IDLE);
    }
}

void handleStateResultError() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[RESULT] Displaying error...");
        DEBUG_PRINTF("[RESULT] Error: %s\n", g_ctx.apiResponse.message.c_str());

        displayClear(COLOR_BG_DARK);

        // Error beep pattern
        buzzerBeepPattern(6, 200, 100);

        if (g_ctx.authData.method == AUTH_PIN) {
            displayPrintCentered("ZLY", SCREEN_HEIGHT / 2 - 20, FONT_SIZE_XLARGE, COLOR_ACCENT_RED);
            displayPrintCentered("KOD", SCREEN_HEIGHT / 2 + 10, FONT_SIZE_XLARGE, COLOR_ACCENT_RED);
            g_ctx.pinFailCount++;
            if (g_ctx.pinFailCount >= 3) {
                g_ctx.pinLockUntil = millis() + 15000; // 15s lockout
                g_ctx.pinFailCount = 0;
                displayPrintCentered("Blokada 15s", SCREEN_HEIGHT - 40, FONT_SIZE_NORMAL, COLOR_TEXT_DIM);
            }
        } else {
            displayDrawHeader("BLAD");
            displayPrintCentered(g_ctx.apiResponse.message.length() ? g_ctx.apiResponse.message : "Brak kolejki", 120, FONT_SIZE_NORMAL, COLOR_ACCENT_RED);
            displayPrintCentered("Sprobuj ponownie", 155, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        }

        g_ctx.needsRedraw = false;
    }
    
    // Display for 5 seconds then return to IDLE
    if (g_ctx.isStateTimeout(TIMEOUT_RESULT_DISPLAY)) {
        DEBUG_PRINTLN("[RESULT] Returning to idle");
        g_ctx.authData.reset();
        g_ctx.apiResponse.reset();
        g_ctx.changeState(STATE_IDLE);
    }
}
