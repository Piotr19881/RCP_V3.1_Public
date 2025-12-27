#include "ui/screen_wifi_list.h"
#include "states.h"
#include "network/wifi_manager.h"
#include "hardware/display.h"
#include "ui_theme.h"
#include "config.h"
#include "storage/preferences.h"

// ===============================================
// CONSTANTS
// ===============================================

#define MAX_VISIBLE_NETWORKS  4
#define NETWORK_ITEM_HEIGHT   48
#define NETWORK_LIST_START_Y  50
#define NETWORK_LIST_MAX_Y    (SCREEN_HEIGHT - 80)
#define TOOLBAR_Y             (SCREEN_HEIGHT - 65)
#define TOOLBAR_HEIGHT        60
#define TOOLBAR_BUTTON_SIZE   44
#define TOOLBAR_ICON_SIZE     22
// BUTTON_HEIGHT is defined in ui_theme.h

// ===============================================
// STATE VARIABLES
// ===============================================

static WiFiNetwork networks[20];  // Max 20 networks
static int networkCount = 0;
static int selectedIndex = -1;
static int scrollOffset = 0;
static bool isScanning = false;

// Utility: trim SSID to fit available width without wrapping
static String truncateToWidth(const String& text, uint16_t maxWidth, uint8_t size) {
    if (TEXT_WIDTH(text, size) <= maxWidth) return text;
    String clipped = text;
    while (clipped.length() > 0 && TEXT_WIDTH(clipped + "...", size) > maxWidth) {
        clipped.remove(clipped.length() - 1);
    }
    return clipped + "...";
}

// ===============================================
// INITIALIZATION
// ===============================================

void screenWiFiListInit() {
    selectedIndex = -1;
    scrollOffset = 0;
    networkCount = 0;
    isScanning = true;
    
    DEBUG_PRINTLN("[WIFI_LIST] Initializing with async scan...");
    
    // Start async WiFi scan
    wifiManagerInit();
    wifiScanNetworks(true);  // Async scan - non-blocking
}

void screenWiFiListUpdate() {
    if (isScanning) {
        int n = wifiScanComplete();
        
        if (n == -1) {
            // Still scanning - show animation on screen
            static unsigned long lastDot = 0;
            static int dotCount = 0;
            
            if (millis() - lastDot > 300) {
                lastDot = millis();
                dotCount = (dotCount % 3) + 1;
                
                // Update scanning text with dots
                displayFillRect(0, 30, SCREEN_WIDTH, 20, COLOR_BG_DARK);
                String scanText = "Skanowanie";
                for (int i = 0; i < dotCount; i++) scanText += ".";
                displayPrintCentered(scanText, 30, FONT_SIZE_NORMAL, COLOR_ACCENT_BLUE);
            }
            return;  // Continue waiting
        }
        
        // Scan complete
        isScanning = false;
        
        if (n > 0) {
            wifiGetNetworksSorted(networks, 20, networkCount);
            DEBUG_PRINTF("[WIFI_LIST] Async scan complete: %d networks\n", networkCount);
            wifiScanDelete();  // Free memory
        } else {
            networkCount = 0;
            DEBUG_PRINTLN("[WIFI_LIST] No networks found");
        }
    }
}

// ===============================================
// DRAWING FUNCTIONS
// ===============================================

void drawNetworkItem(int index, int16_t y, bool selected) {
    if (index >= networkCount) return;
    
    WiFiNetwork& net = networks[index];
    
    // Background
    uint16_t bgColor = selected ? COLOR_SELECTED : COLOR_BG_LIGHT;
    int itemWidth = SCREEN_WIDTH - 10;
    displayFillRect(5, y, itemWidth, NETWORK_ITEM_HEIGHT - 2, bgColor);
    displayDrawRect(5, y, itemWidth, NETWORK_ITEM_HEIGHT - 2, COLOR_BORDER);
    
    // Signal strength bars
    int bars = net.getSignalBars();
    uint16_t signalColor = net.getSignalColor();
    
    for (int i = 0; i < 4; i++) {
        int barHeight = 4 + i * 3;
        int barY = y + 25 - barHeight;
        uint16_t color = (i < bars) ? signalColor : COLOR_TEXT_DARK;
        displayFillRect(15 + i * 5, barY, 4, barHeight, color);
    }
    
    // Check if this is the saved network and determine color
    String savedSSID = storageGetWiFiSSID();
    int savedStatus = storageGetWiFiStatus();
    uint16_t ssidColor = COLOR_TEXT_WHITE;  // Default color
    
    if (net.ssid == savedSSID) {
        // This is the saved network - color it based on last connection status
        if (savedStatus == 1) {  // WIFI_STATUS_OK
            ssidColor = COLOR_ACCENT_GREEN;  // Green for successful connection
        } else if (savedStatus == 2) {  // WIFI_STATUS_AUTH_FAILED
            ssidColor = COLOR_ACCENT_ORANGE;  // Orange for auth failed
        }
    }
    
    // SSID with color
    displaySetCursor(45, y + 8);
    displaySetTextSize(FONT_SIZE_SMALL);
    displaySetTextColor(ssidColor);  // Use determined color
    displaySetTextWrap(false);
    
    String ssid = truncateToWidth(net.ssid, SCREEN_WIDTH - 70, FONT_SIZE_SMALL);
    displayPrint(ssid.c_str());
    displaySetTextWrap(true);
    
    // RSSI value
    displaySetCursor(45, y + 26);
    displaySetTextSize(FONT_SIZE_SMALL);
    displaySetTextColor(COLOR_TEXT_GRAY);
    displayPrint(String(net.rssi) + " dBm");
    
    // Lock icon if secured
    if (net.isSecured) {
        displayDrawLockIcon(SCREEN_WIDTH - 25, y + 15, COLOR_ACCENT_YELLOW);
    }
}

void drawToolbar() {
    // Toolbar background
    displayFillRect(0, TOOLBAR_Y, SCREEN_WIDTH, TOOLBAR_HEIGHT, COLOR_BG_LIGHT);
    displayDrawLine(0, TOOLBAR_Y, SCREEN_WIDTH, TOOLBAR_Y, COLOR_BORDER);
    
    int btnX1 = 8;
    int btnX2 = 68;
    int btnX3 = 128;
    int btnX4 = 188;
    int btnY = TOOLBAR_Y + 8;
    
    // Refresh button (circular arrow icon)
    bool refreshEnabled = !isScanning;
    uint16_t refreshColor = refreshEnabled ? COLOR_BUTTON_BG : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX1, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, refreshColor);
    displayDrawRoundRect(btnX1, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw circular arrow
    int cx = btnX1 + TOOLBAR_BUTTON_SIZE / 2;
    int cy = btnY + TOOLBAR_BUTTON_SIZE / 2;
    displayDrawCircle(cx, cy, 10, COLOR_TEXT_WHITE);
    displayFillTriangle(cx + 10, cy - 2, cx + 10, cy + 2, cx + 14, cy, COLOR_TEXT_WHITE);
    
    // Connect button (lightning/plug icon)
    bool connectEnabled = (selectedIndex >= 0);
    uint16_t connectColor = connectEnabled ? COLOR_ACCENT_GREEN : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX2, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, connectColor);
    displayDrawRoundRect(btnX2, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw lightning bolt
    int lx = btnX2 + TOOLBAR_BUTTON_SIZE / 2;
    int ly = btnY + 12;
    displayFillTriangle(lx, ly, lx - 5, ly + 10, lx + 2, ly + 10, COLOR_TEXT_WHITE);
    displayFillTriangle(lx, ly + 20, lx + 5, ly + 10, lx - 2, ly + 10, COLOR_TEXT_WHITE);
    
    // Up arrow button
    bool upEnabled = (scrollOffset > 0);
    uint16_t upColor = upEnabled ? COLOR_BUTTON_BG : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX3, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, upColor);
    displayDrawRoundRect(btnX3, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw up triangle
    int ux = btnX3 + TOOLBAR_BUTTON_SIZE / 2;
    int uy = btnY + TOOLBAR_BUTTON_SIZE - 12;
    displayFillTriangle(ux, uy - 10, ux - 8, uy + 5, ux + 8, uy + 5, COLOR_TEXT_WHITE);
    
    // Down arrow button
    int maxScroll = networkCount - MAX_VISIBLE_NETWORKS;
    bool downEnabled = (scrollOffset < maxScroll && maxScroll > 0);
    uint16_t downColor = downEnabled ? COLOR_BUTTON_BG : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX4, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, downColor);
    displayDrawRoundRect(btnX4, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw down triangle
    int dx = btnX4 + TOOLBAR_BUTTON_SIZE / 2;
    int dy = btnY + 12;
    displayFillTriangle(dx, dy + 10, dx - 8, dy - 5, dx + 8, dy - 5, COLOR_TEXT_WHITE);
}

void screenWiFiListDraw() {
    displayClear(COLOR_BG_DARK);
    displayDrawHeader("WYBIERZ SIEC WiFi");
    
    if (isScanning) {
        displayPrintCentered("Skanowanie sieci...", 100, FONT_SIZE_NORMAL, COLOR_TEXT_WHITE);
        return;
    }
    
    if (networkCount == 0) {
        displayPrintCentered("Brak sieci WiFi", 80, FONT_SIZE_NORMAL, COLOR_TEXT_ERROR);
        displayPrintCentered("Dotknij ODSWIEZ", 110, FONT_SIZE_SMALL, COLOR_TEXT_DIM);
    } else {
        // Draw visible networks
        int visibleCount = (networkCount < MAX_VISIBLE_NETWORKS) ? networkCount : MAX_VISIBLE_NETWORKS;
        
        for (int i = 0; i < visibleCount; i++) {
            int netIndex = scrollOffset + i;
            if (netIndex >= networkCount) break;
            
            int16_t y = NETWORK_LIST_START_Y + i * NETWORK_ITEM_HEIGHT;
            
            // Make sure network doesn't overlap toolbar
            if (y + NETWORK_ITEM_HEIGHT > NETWORK_LIST_MAX_Y) break;
            
            bool selected = (netIndex == selectedIndex);
            drawNetworkItem(netIndex, y, selected);
        }
    }
    
    // Draw toolbar at bottom
    drawToolbar();
}

// ===============================================
// TOUCH HANDLING
// ===============================================

bool screenWiFiListHandleTouch(int16_t x, int16_t y) {
    DEBUG_PRINTF("[WIFI_LIST] Touch at: %d, %d\n", x, y);
    
    // Check toolbar buttons first (to prevent conflict with network list)
    if (y >= TOOLBAR_Y) {
        int btnY = TOOLBAR_Y + 8;
        int btnX1 = 8;
        int btnX2 = 68;
        int btnX3 = 128;
        int btnX4 = 188;
        
        // Refresh button
        if (x >= btnX1 && x <= btnX1 + TOOLBAR_BUTTON_SIZE && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            if (!isScanning) {
                DEBUG_PRINTLN("[WIFI_LIST] Refresh pressed");
                screenWiFiListInit();
                screenWiFiListDraw();
            }
            return false;
        }
        
        // Connect button
        if (x >= btnX2 && x <= btnX2 + TOOLBAR_BUTTON_SIZE && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            if (selectedIndex >= 0) {
                DEBUG_PRINTLN("[WIFI_LIST] Connect pressed");
                return true;  // Signal state change
            }
            return false;
        }
        
        // Up arrow
        if (x >= btnX3 && x <= btnX3 + TOOLBAR_BUTTON_SIZE && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            if (scrollOffset > 0) {
                scrollOffset--;
                screenWiFiListDraw();
            }
            return false;
        }
        
        // Down arrow
        if (x >= btnX4 && x <= btnX4 + TOOLBAR_BUTTON_SIZE && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            int maxScroll = networkCount - MAX_VISIBLE_NETWORKS;
            if (scrollOffset < maxScroll && maxScroll > 0) {
                scrollOffset++;
                screenWiFiListDraw();
            }
            return false;
        }
    }
    
    // Check network list items (only if touch is in list area)
    if (y >= NETWORK_LIST_START_Y && y < NETWORK_LIST_MAX_Y) {
        if (x >= 5 && x <= SCREEN_WIDTH - 5) {
            int itemIndex = (y - NETWORK_LIST_START_Y) / NETWORK_ITEM_HEIGHT;
            int netIndex = scrollOffset + itemIndex;
            
            if (itemIndex < MAX_VISIBLE_NETWORKS && netIndex < networkCount) {
                selectedIndex = netIndex;
                DEBUG_PRINTF("[WIFI_LIST] Selected network: %s\n", networks[selectedIndex].ssid.c_str());
                screenWiFiListDraw();
                return false;
            }
        }
    }
    
    return false;
}

// ===============================================
// GETTERS
// ===============================================

int screenWiFiListGetSelected() {
    return selectedIndex;
}

String screenWiFiListGetSelectedSSID() {
    if (selectedIndex >= 0 && selectedIndex < networkCount) {
        return networks[selectedIndex].ssid;
    }
    return "";
}

bool screenWiFiListIsSelectedSecured() {
    if (selectedIndex >= 0 && selectedIndex < networkCount) {
        return networks[selectedIndex].isSecured;
    }
    return false;
}
