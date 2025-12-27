#include <Arduino.h>
#include <WiFi.h>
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
void checkFactoryReset();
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

// ===============================================
// GLOBAL CONTEXT
// ===============================================

SystemContext g_ctx;

// ===============================================
// SETUP
// ===============================================

void setup() {
    // Initialize USB CDC Serial (for ESP32-S3-USB-OTG)
    Serial.begin(SERIAL_BAUD_RATE);
    delay(2000);  // Wait for USB CDC to initialize
    
    // Force output to USB CDC
    Serial.setDebugOutput(true);
    
    Serial.println("\n\n");
    Serial.println("=================================");
    Serial.println("    RCP System Starting...");
    Serial.println("=================================");
    
    if (psramFound()) {
        Serial.println("✓ PSRAM OK");
        Serial.printf("Size: %.2f MB\n", ESP.getPsramSize() / 1024.0 / 1024.0);
    } else {
        Serial.println("✗ PSRAM NOT FOUND!");
    }

    
    DEBUG_PRINTLN("\n\n=================================");
    DEBUG_PRINTLN("    RCP System Starting...");
    DEBUG_PRINTLN("=================================\n");
    
    // Initialize hardware
    initHardware();
    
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
    
    // Check for factory reset (hold touch for 5s during boot)
    checkFactoryReset();
    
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
    
    // Save to NVS (TODO: add storage functions)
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
// FACTORY RESET CHECK
// ===============================================

void checkFactoryReset() {
    DEBUG_PRINTLN("[RESET] Checking for factory reset request...");
    
    // Display prompt
    displayClear(COLOR_BG_DARK);
    displayPrintCentered("Przytrzymaj ekran", 100, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    displayPrintCentered("przez 5 sekund aby", 120, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    displayPrintCentered("zresetowac ustawienia", 140, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
    
    unsigned long startTime = millis();
    unsigned long timeout = 3000; // Show message for 3 seconds
    
    while (millis() - startTime < timeout) {
        touchUpdate();
        
        if (touchIsLongPress(TIMEOUT_FACTORY_RESET)) {
            // Factory reset triggered!
            DEBUG_PRINTLN("[RESET] Factory reset triggered!");
            
            displayClear(COLOR_ACCENT_RED);
            displayPrintCentered("RESETOWANIE...", 100, FONT_SIZE_LARGE, COLOR_TEXT_WHITE);
            
            delay(1000);
            storageFactoryReset();
            // storageFactoryReset() will restart device
        }
        
        delay(10);
    }
    
    DEBUG_PRINTLN("[RESET] No factory reset requested");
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
    
    // Wait a moment for display
    if (g_ctx.getStateElapsedTime() > 1000) {
        // Check if WiFi credentials exist in NVS
        bool hasCredentials = storageHasWiFiCredentials();
        
        DEBUG_PRINTF("[BOOT] WiFi credentials check: %s\n", hasCredentials ? "FOUND" : "NOT FOUND");
        
        if (hasCredentials) {
            String ssid = storageGetWiFiSSID();
            DEBUG_PRINTF("[BOOT] Saved network: %s\n", ssid.c_str());
            
            // Update display before transitioning
            displayClear(COLOR_BG_DARK);
            displayDrawHeader("SYSTEM RCP");
            displayPrintCentered("Znaleziono siec:", 90, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
            displayPrintCentered(ssid, 120, FONT_SIZE_NORMAL, COLOR_TEXT_HIGHLIGHT);
            delay(800);
            
            g_ctx.changeState(STATE_WIFI_CONNECTING);
        } else {
            DEBUG_PRINTLN("[BOOT] No credentials, showing WiFi setup...");
            
            // Update display before transitioning
            displayClear(COLOR_BG_DARK);
            displayDrawHeader("SYSTEM RCP");
            displayPrintCentered("Brak konfiguracji WiFi", 90, FONT_SIZE_NORMAL, COLOR_TEXT_WARNING);
            displayPrintCentered("Konfiguracja sieci...", 120, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
            delay(1000);
            
            g_ctx.changeState(STATE_WIFI_LIST);
        }
    }
}

void handleStateWiFiConnecting() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[WIFI] Connecting to network...");
        
        // Use WiFi credentials from g_ctx (entered by user)
        String ssid = g_ctx.wifiSSID;
        String password = g_ctx.wifiPassword;
        
        DEBUG_PRINTF("[WIFI] SSID: %s, Password length: %d\n", ssid.c_str(), password.length());
        
        // Display connecting message
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("LACZENIE WIFI");
        displayPrintCentered("Laczenie z siecia:", 90, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
        displayPrintCentered(ssid, 120, FONT_SIZE_NORMAL, COLOR_TEXT_HIGHLIGHT);
        displayPrintCentered("Prosze czekac...", 160, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        // Set WiFi mode and begin connection
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), password.c_str());
        
        DEBUG_PRINTLN("[WIFI] Connection attempt started");
        
        g_ctx.needsRedraw = false;
    }
    
    // Check connection status
    if (WiFi.status() == WL_CONNECTED) {
        DEBUG_PRINTLN("[WIFI] Connected successfully!");
        DEBUG_PRINTF("[WIFI] IP: %s\n", WiFi.localIP().toString().c_str());
        g_ctx.changeState(STATE_CONNECTED);
        return;
    }
    
    // Check for timeout or failure
    if (g_ctx.isStateTimeout(WIFI_TIMEOUT_MS)) {
        wl_status_t status = WiFi.status();
        DEBUG_PRINTF("[WIFI] Connection timeout or failed (status: %d)\n", status);
        
        WiFi.disconnect();
        
        // Show error and go to WiFi list
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("BLAD POLACZENIA");
        displayPrintCentered("Nie mozna polaczyc", 90, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
        displayPrintCentered("z siecia WiFi", 120, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
        displayPrintCentered("Dotknij ekran aby kontynuowac", 180, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        delay(2000);
        g_ctx.changeState(STATE_WIFI_LIST);
    }
}

void handleStateWiFiList() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[WIFI] Displaying network list...");
        
        // Initialize and scan networks
        screenWiFiListInit();
        screenWiFiListDraw();
        
        g_ctx.needsRedraw = false;
    }
    
    // Handle touch input
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        bool shouldConnect = screenWiFiListHandleTouch(x, y);
        
        if (shouldConnect) {
            String ssid = screenWiFiListGetSelectedSSID();
            bool isSecured = screenWiFiListIsSelectedSecured();
            
            if (isSecured) {
                // Go to keyboard for password
                g_ctx.wifiSSID = ssid;
                g_ctx.changeState(STATE_WIFI_KEYBOARD);
            } else {
                // Connect directly to open network
                g_ctx.wifiSSID = ssid;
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
        displayDrawHeader("BLAD POLACZENIA");
        
        displayPrintCentered("Nie udalo sie polaczyc", 70, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
        displayPrintCentered("z siecia WiFi", 95, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
        
        if (g_ctx.wifiSSID.length() > 0) {
            displayPrintCentered(g_ctx.wifiSSID, 125, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        }
        
        displayPrintCentered("Sprawdz haslo i sprobuj ponownie", 160, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
        
        // Buttons
        displayDrawButton(30, 200, 120, 35, "SPROBUJ", COLOR_BUTTON_BG, COLOR_TEXT_WHITE, false);
        displayDrawButton(170, 200, 120, 35, "POWROT", COLOR_ACCENT_RED, COLOR_TEXT_WHITE, false);
        
        g_ctx.needsRedraw = false;
    }
    
    // Handle touch input
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        // Retry button - go back to keyboard/list
        if (x >= 30 && x <= 150 && y >= 200 && y <= 235) {
            DEBUG_PRINTLN("[WIFI_ERROR] Retry pressed");
            g_ctx.changeState(STATE_WIFI_LIST);
        }
        // Return button
        else if (x >= 170 && x <= 290 && y >= 200 && y <= 235) {
            DEBUG_PRINTLN("[WIFI_ERROR] Return pressed");
            g_ctx.changeState(STATE_WIFI_LIST);
        }
    }
    
    // Auto-return to WiFi list after 15 seconds
    if (g_ctx.isStateTimeout(15000)) {
        DEBUG_PRINTLN("[WIFI_ERROR] Timeout, returning to list");
        g_ctx.changeState(STATE_WIFI_LIST);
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
        
        // WiFi status bar at top
        String statusText = "WiFi: ";
        if (g_ctx.isConnected) {
            statusText += "\x1A ";  // Connected symbol
            statusText += WiFi.SSID();
        } else {
            statusText += "Brak";  
        }
        displaySetCursor(10, 25);
        displaySetTextSize(FONT_SIZE_SMALL);
        displaySetTextColor(g_ctx.isConnected ? COLOR_ACCENT_GREEN : COLOR_ACCENT_RED);
        displayPrint(statusText.c_str());
        
        // IP address
        if (g_ctx.isConnected) {
            displaySetCursor(200, 25);
            displaySetTextSize(FONT_SIZE_SMALL);
            displaySetTextColor(COLOR_TEXT_GRAY);
            displayPrint(wifiGetIP().c_str());
        }
        
        // Separator line
        displayDrawLine(10, 38, 310, 38, COLOR_BORDER);
        
        // RFID Card section (top half)
        displayFillRoundRect(60, 50, 200, 70, 8, COLOR_BG_LIGHT);
        displayDrawRoundRect(60, 50, 200, 70, 8, COLOR_ACCENT_BLUE);
        
        // RFID icon (simple card representation)
        displayDrawRoundRect(90, 70, 50, 30, 3, COLOR_ACCENT_BLUE);
        displayFillCircle(115, 85, 8, COLOR_ACCENT_YELLOW);
        
        // RFID text
        displaySetCursor(150, 75);
        displaySetTextSize(FONT_SIZE_NORMAL);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displayPrint("Przyloz");
        displaySetCursor(150, 92);
        displayPrint("karte");
        
        // "lub" separator
        displayPrintCentered("- lub -", 130, FONT_SIZE_SMALL, COLOR_TEXT_GRAY);
        
        // PIN CODE button (bottom half)
        displayFillRoundRect(60, 150, 200, 45, 8, COLOR_BUTTON_BG);
        displayDrawRoundRect(60, 150, 200, 45, 8, COLOR_ACCENT_GREEN);
        
        // PIN icon (keypad symbol)
        displayDrawRoundRect(75, 160, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(87, 160, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(99, 160, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(75, 172, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(87, 172, 8, 8, 2, COLOR_TEXT_WHITE);
        displayDrawRoundRect(99, 172, 8, 8, 2, COLOR_TEXT_WHITE);
        
        // PIN button text
        displaySetCursor(120, 167);
        displaySetTextSize(FONT_SIZE_NORMAL);
        displaySetTextColor(COLOR_TEXT_WHITE);
        displayPrint("Wprowadz KOD");
        
        // Footer hint
        displayPrintCentered("Dotknij aby wprowadzic 11-cyfrowy kod PIN", 210, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
        
        g_ctx.needsRedraw = false;
    }
    
    // Poll RFID reader
    if (rfidPoll()) {
        g_ctx.authData.method = AUTH_RFID;
        g_ctx.authData.uid = rfidGetUID();
        g_ctx.authData.timestamp = millis();
        DEBUG_PRINTF("[IDLE] RFID detected: %s\n", g_ctx.authData.uid.c_str());
        
        // Display RFID code on screen - full width
        displayFillRoundRect(5, 45, 310, 80, 8, COLOR_ACCENT_GREEN);
        displayDrawRoundRect(5, 45, 310, 80, 8, COLOR_TEXT_WHITE);
        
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
        
        delay(2000);  // Show for 2 seconds
        g_ctx.changeState(STATE_PROCESSING);
    }
    
    // Check touch on PIN CODE button
    touchUpdate();
    if (touchWasTouched()) {
        int16_t x, y;
        touchGetPoint(&x, &y);
        
        // PIN button area (60, 150, 200, 45)
        if (x >= 60 && x <= 260 && y >= 150 && y <= 195) {
            DEBUG_PRINTLN("[IDLE] PIN CODE button pressed");
            g_ctx.authData.reset();
            g_ctx.authData.method = AUTH_PIN;
            g_ctx.changeState(STATE_PIN_ENTRY);
        }
    }
    
    // TODO: Check WiFi connection (keepalive)
    // if (!WiFi.isConnected()) {
    //     g_ctx.changeState(STATE_WIFI_CONNECTING);
    // }
}

void handleStatePinEntry() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[PIN] Showing PIN entry...");
        
        // Initialize PIN data
        g_ctx.authData.pin = "";
        g_ctx.authData.method = AUTH_PIN;
        g_ctx.lastTouchTime = millis();  // Initialize interaction timer
        
        // Draw PIN entry screen
        screenPinDraw();
        
        g_ctx.needsRedraw = false;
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
    static int processingStep = 0;
    static bool photoTaken = false;
    static bool ftpUploaded = false;
    
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[PROCESSING] Starting verification...");
        
        displayClear(COLOR_BG_DARK);
        displayDrawHeader("WERYFIKACJA");
        displayPrintCentered("Prosze czekac...", 100, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
        
        processingStep = 0;
        photoTaken = false;
        ftpUploaded = false;
        g_ctx.apiResponse.reset();
        g_ctx.isProcessing = true;
        g_ctx.needsRedraw = false;
    }
    
    if (g_ctx.isProcessing) {
        // Step 0: Take photo
        if (processingStep == 0) {
            displayFillRect(10, 130, 300, 20, COLOR_BG_DARK);
            displayPrintCentered("Robie zdjecie...", 130, FONT_SIZE_SMALL, COLOR_TEXT_HIGHLIGHT);
            DEBUG_PRINTLN("[PROCESSING] Taking photo...");
            
            if (cameraIsInitialized() && cameraTakePhoto()) {
                DEBUG_PRINTLN("[PROCESSING] Photo captured");
                photoTaken = true;
                processingStep = 1;
            } else {
                DEBUG_PRINTLN("[PROCESSING] Camera failed, continue without photo");
                photoTaken = false;
                processingStep = 2; // Skip FTP
            }
            delay(200);
        }
        
        // Step 1: Upload to FTP (only if photo was taken)
        else if (processingStep == 1) {
            displayFillRect(10, 130, 300, 20, COLOR_BG_DARK);
            displayPrintCentered("Wysylanie zdjecia...", 130, FONT_SIZE_SMALL, COLOR_TEXT_HIGHLIGHT);
            DEBUG_PRINTLN("[PROCESSING] Uploading photo to FTP...");
            
            String uidLabel = (g_ctx.authData.method == AUTH_RFID && g_ctx.authData.uid.length() > 0)
                                ? g_ctx.authData.uid : String("PIN");
            uidLabel.replace(" ", "");
            
            String filename = "rcp_" + String(millis()) + "_" + uidLabel + ".jpg";
            uint8_t* buffer = cameraGetBuffer();
            size_t size = cameraGetBufferSize();
            
            if (buffer && size > 0) {
                bool ftpSuccess = ftpUploadPhoto(buffer, size, filename.c_str());
                if (ftpSuccess) {
                    DEBUG_PRINTLN("[PROCESSING] FTP upload successful");
                    g_ctx.authData.filename = filename;
                    ftpUploaded = true;
                } else {
                    DEBUG_PRINTF("[PROCESSING] FTP upload failed: %s\n", ftpGetLastError().c_str());
                }
            } else {
                DEBUG_PRINTLN("[PROCESSING] No photo buffer available");
            }
            
            cameraFreeBuffer();
            processingStep = 2;
            delay(200);
        }
        
        // Step 2: Call API and show result
        else if (processingStep == 2) {
            displayFillRect(10, 130, 300, 20, COLOR_BG_DARK);
            displayPrintCentered("Weryfikacja...", 130, FONT_SIZE_SMALL, COLOR_TEXT_HIGHLIGHT);
            DEBUG_PRINTLN("[PROCESSING] Calling API...");
            
            AuthData authToSend = g_ctx.authData;
            if (!ftpUploaded) {
                authToSend.filename = ""; // avoid pointing to missing file
            }
            
            bool apiOk = apiSendAuth(authToSend, g_ctx.apiResponse);
            if (!apiOk) {
                g_ctx.apiResponse.success = false;
                g_ctx.apiResponse.message = apiGetLastError();
            }
            
            g_ctx.isProcessing = false;
            if (g_ctx.apiResponse.success) {
                g_ctx.changeState(STATE_RESULT_SUCCESS);
            } else {
                g_ctx.changeState(STATE_RESULT_ERROR);
            }
        }
    }
}

void handleStateResultSuccess() {
    if (g_ctx.needsRedraw) {
        DEBUG_PRINTLN("[RESULT] Displaying success...");
        DEBUG_PRINTF("[RESULT] Welcome: %s\n", g_ctx.apiResponse.name.c_str());
        
        // TODO: Display "Witaj [Name]" with green background
        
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
        
        // TODO: Display error message with red background
        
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
