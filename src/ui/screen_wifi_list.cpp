#include "ui/screen_wifi_list.h"
#include "states.h"
#include "network/wifi_manager.h"
#include "hardware/display.h"
#include "ui_theme.h"
#include "config.h"

// ===============================================
// CONSTANTS
// ===============================================

#define MAX_VISIBLE_NETWORKS  3
#define NETWORK_ITEM_HEIGHT   45
#define NETWORK_LIST_START_Y  40
#define NETWORK_LIST_MAX_Y    175
#define TOOLBAR_Y             180
#define TOOLBAR_HEIGHT        60
#define TOOLBAR_BUTTON_SIZE   50
#define TOOLBAR_ICON_SIZE     24
// BUTTON_HEIGHT is defined in ui_theme.h

// ===============================================
// STATE VARIABLES
// ===============================================

static WiFiNetwork networks[20];  // Max 20 networks
static int networkCount = 0;
static int selectedIndex = -1;
static int scrollOffset = 0;
static bool isScanning = false;

// ===============================================
// INITIALIZATION
// ===============================================

void screenWiFiListInit() {
    selectedIndex = -1;
    scrollOffset = 0;
    networkCount = 0;
    isScanning = true;
    
    DEBUG_PRINTLN("[WIFI_LIST] Initializing...");
    
    // Start WiFi scan
    wifiManagerInit();
    int n = wifiScanNetworks(false);  // Blocking scan
    
    if (n > 0) {
        wifiGetNetworksSorted(networks, 20, networkCount);
        DEBUG_PRINTF("[WIFI_LIST] Found %d networks\n", networkCount);
    }
    
    isScanning = false;
}

// ===============================================
// DRAWING FUNCTIONS
// ===============================================

void drawNetworkItem(int index, int16_t y, bool selected) {
    if (index >= networkCount) return;
    
    WiFiNetwork& net = networks[index];
    
    // Background
    uint16_t bgColor = selected ? COLOR_SELECTED : COLOR_BG_LIGHT;
    displayFillRect(5, y, 280, NETWORK_ITEM_HEIGHT - 2, bgColor);
    displayDrawRect(5, y, 280, NETWORK_ITEM_HEIGHT - 2, COLOR_BORDER);
    
    // Signal strength bars
    int bars = net.getSignalBars();
    uint16_t signalColor = net.getSignalColor();
    
    for (int i = 0; i < 4; i++) {
        int barHeight = 4 + i * 3;
        int barY = y + 25 - barHeight;
        uint16_t color = (i < bars) ? signalColor : COLOR_TEXT_DARK;
        displayFillRect(15 + i * 5, barY, 4, barHeight, color);
    }
    
    // SSID
    displaySetCursor(45, y + 8);
    displaySetTextSize(FONT_SIZE_NORMAL);
    displaySetTextColor(COLOR_TEXT_WHITE);
    
    String ssid = net.ssid;
    if (ssid.length() > 20) {
        ssid = ssid.substring(0, 20) + "...";
    }
    displayPrint(ssid.c_str());
    
    // RSSI value
    displaySetCursor(45, y + 26);
    displaySetTextSize(FONT_SIZE_SMALL);
    displaySetTextColor(COLOR_TEXT_GRAY);
    displayPrint(String(net.rssi) + " dBm");
    
    // Lock icon if secured
    if (net.isSecured) {
        displayDrawLockIcon(260, y + 15, COLOR_ACCENT_YELLOW);
    }
}

void drawToolbar() {
    // Toolbar background
    displayFillRect(0, TOOLBAR_Y, 320, TOOLBAR_HEIGHT, COLOR_BG_LIGHT);
    displayDrawLine(0, TOOLBAR_Y, 320, TOOLBAR_Y, COLOR_BORDER);
    
    int btnX1 = 10;
    int btnX2 = 80;
    int btnX3 = 180;
    int btnX4 = 250;
    int btnY = TOOLBAR_Y + 5;
    
    // Refresh button (circular arrow icon)
    bool refreshEnabled = !isScanning;
    uint16_t refreshColor = refreshEnabled ? COLOR_BUTTON_BG : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX1, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, refreshColor);
    displayDrawRoundRect(btnX1, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw circular arrow
    int cx = btnX1 + 25;
    int cy = btnY + 25;
    displayDrawCircle(cx, cy, 12, COLOR_TEXT_WHITE);
    displayFillTriangle(cx + 12, cy - 2, cx + 12, cy + 2, cx + 16, cy, COLOR_TEXT_WHITE);
    
    // Connect button (lightning/plug icon)
    bool connectEnabled = (selectedIndex >= 0);
    uint16_t connectColor = connectEnabled ? COLOR_ACCENT_GREEN : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX2, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, connectColor);
    displayDrawRoundRect(btnX2, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw lightning bolt
    int lx = btnX2 + 25;
    int ly = btnY + 15;
    displayFillTriangle(lx, ly, lx - 5, ly + 10, lx + 2, ly + 10, COLOR_TEXT_WHITE);
    displayFillTriangle(lx, ly + 20, lx + 5, ly + 10, lx - 2, ly + 10, COLOR_TEXT_WHITE);
    
    // Up arrow button
    bool upEnabled = (scrollOffset > 0);
    uint16_t upColor = upEnabled ? COLOR_BUTTON_BG : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX3, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, upColor);
    displayDrawRoundRect(btnX3, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw up triangle
    int ux = btnX3 + 25;
    int uy = btnY + 30;
    displayFillTriangle(ux, uy - 10, ux - 8, uy + 5, ux + 8, uy + 5, COLOR_TEXT_WHITE);
    
    // Down arrow button
    int maxScroll = networkCount - MAX_VISIBLE_NETWORKS;
    bool downEnabled = (scrollOffset < maxScroll && maxScroll > 0);
    uint16_t downColor = downEnabled ? COLOR_BUTTON_BG : COLOR_TEXT_DARK;
    displayFillRoundRect(btnX4, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, downColor);
    displayDrawRoundRect(btnX4, btnY, TOOLBAR_BUTTON_SIZE, TOOLBAR_BUTTON_SIZE, 5, COLOR_BORDER);
    // Draw down triangle
    int dx = btnX4 + 25;
    int dy = btnY + 20;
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
        int btnY = TOOLBAR_Y + 5;
        
        // Refresh button (10-60)
        if (x >= 10 && x <= 60 && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            if (!isScanning) {
                DEBUG_PRINTLN("[WIFI_LIST] Refresh pressed");
                screenWiFiListInit();
                screenWiFiListDraw();
            }
            return false;
        }
        
        // Connect button (80-130)
        if (x >= 80 && x <= 130 && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            if (selectedIndex >= 0) {
                DEBUG_PRINTLN("[WIFI_LIST] Connect pressed");
                return true;  // Signal state change
            }
            return false;
        }
        
        // Up arrow (180-230)
        if (x >= 180 && x <= 230 && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
            if (scrollOffset > 0) {
                scrollOffset--;
                screenWiFiListDraw();
            }
            return false;
        }
        
        // Down arrow (250-300)
        if (x >= 250 && x <= 300 && y >= btnY && y <= btnY + TOOLBAR_BUTTON_SIZE) {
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
        if (x >= 5 && x <= 285) {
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
