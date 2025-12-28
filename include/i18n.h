#ifndef I18N_H
#define I18N_H

#include <Arduino.h>

// ===============================================
// LANGUAGE CODES
// ===============================================

enum Language {
    LANG_POLISH = 0,
    LANG_ENGLISH = 1
};

// ===============================================
// TRANSLATION KEYS
// ===============================================

enum TranslationKey {
    // Language selection
    T_SELECT_LANGUAGE,
    T_LANGUAGE_POLISH,
    T_LANGUAGE_ENGLISH,
    T_TOUCH_TO_SELECT,
    
    // Boot & System
    T_SYSTEM_STARTING,
    T_CHECKING,
    T_OFFLINE_MODE,
    T_STARTING,
    T_LOCAL_DATA,
    T_ERROR,
    T_NO_SD_CARD,
    T_INSERT_CARD_RESTART,
    T_DATABASE_ERROR,
    T_NETWORK_FOUND,
    
    // WiFi
    T_WIFI_CONNECTING,
    T_CONNECTING_TO,
    T_PLEASE_WAIT,
    T_CONNECTED,
    T_CONNECTED_TO,
    T_LOADING_APP,
    T_CONNECTION_ERROR,
    T_COULD_NOT_CONNECT,
    T_CHANGE_NETWORK,
    T_SELECT_WIFI,
    T_SCANNING,
    T_NO_NETWORKS,
    T_TOUCH_REFRESH,
    
    // Main screen
    T_PLACE_CARD,
    T_OR,
    T_ENTER_CODE,
    T_TOUCH_TO_ENTER,
    T_11_DIGIT_PIN,
    T_MODE_OFFLINE,
    T_MODE_LOCAL_DB,
    
    // PIN Entry
    T_ENTER_PIN_CODE,
    
    // Processing
    T_VERIFICATION,
    T_CHECKING_CODE,
    T_REGISTRATION,
    T_LOCAL_VERIFICATION,
    
    // Results
    T_WELCOME,
    T_GOODBYE,
    T_WRONG_CODE,
    T_LOCKOUT,
    T_ERROR_UPPER,
    T_NO_ACCESS,
    T_TRY_AGAIN,
    T_SAVED_LOCALLY,
    T_ACCOUNT_INACTIVE,
    
    // Settings
    T_SETTINGS,
    T_CHANGE_ACCESS_CODE,
    T_API_SETTINGS,
    T_SYSTEM_INFO,
    T_FACTORY_RESET,
    T_TOUCH_NUMBER_SELECT,
    T_HOLD_3S_EXIT,
    T_NEW_CODE_11_DIGITS,
    T_TOUCH_DIGITS_0_9,
    T_BACKSPACE_DELETE,
    T_OK_SAVE_CODE,
    T_CODE_CHANGED,
    T_SAVE_ERROR,
    T_NEW_API_URL,
    T_CURRENT,
    T_KEYBOARD_BELOW,
    T_OK_SAVE_URL,
    T_CANCEL,
    T_URL_SAVED,
    T_FREE_HEAP,
    T_HOLD_5S_CONFIRM,
    T_TO_CONFIRM,
    
    // RFID
    T_RFID_CARD,
    
    // Common
    T_IP,
    T_ON,
    T_OFF,
    T_OK,
    T_BACK,
    
    // Total count
    T_KEY_COUNT
};

// ===============================================
// TRANSLATION TABLE
// ===============================================

#define LANG_COUNT 2

static const char* translations[T_KEY_COUNT][LANG_COUNT] = {
    // Language selection
    {"Wybierz jezyk", "Select language"},
    {"Polski", "Polish"},
    {"Angielski", "English"},
    {"Dotknij aby wybrac", "Touch to select"},
    
    // Boot & System
    {"SYSTEM RCP", "RCP SYSTEM"},
    {"Sprawdzanie...", "Checking..."},
    {"TRYB OFFLINE", "OFFLINE MODE"},
    {"Uruchamianie...", "Starting..."},
    {"Dane lokalne", "Local data"},
    {"BLAD", "ERROR"},
    {"Brak karty SD", "No SD card"},
    {"Wloz karte i zrestartuj", "Insert card and restart"},
    {"Baza danych", "Database"},
    {"Znaleziono siec:", "Network found:"},
    
    // WiFi
    {"LACZENIE WIFI", "CONNECTING WIFI"},
    {"Laczenie z siecia:", "Connecting to:"},
    {"Prosze czekac...", "Please wait..."},
    {"POLACZONO!", "CONNECTED!"},
    {"Polaczono z siecia:", "Connected to:"},
    {"Ladowanie aplikacji...", "Loading app..."},
    {"BLAD POLACZENIA", "CONNECTION ERROR"},
    {"Nie udalo sie polaczyc", "Could not connect"},
    {"ZMIEN SIEC", "CHANGE NETWORK"},
    {"WYBIERZ SIEC WiFi", "SELECT WiFi NETWORK"},
    {"Skanowanie", "Scanning"},
    {"Brak sieci WiFi", "No WiFi networks"},
    {"Dotknij ODSWIEZ", "Touch REFRESH"},
    
    // Main screen
    {"Przyloz\nkarte", "Place\ncard"},
    {"- lub -", "- or -"},
    {"Wprowadz\nKOD", "Enter\nCODE"},
    {"Dotknij aby wprowadzic", "Touch to enter"},
    {"11-cyfrowy kod PIN", "11-digit PIN code"},
    {"TRYB: OFFLINE (lokalna baza)", "MODE: OFFLINE (local database)"},
    {"Dane lokalne", "Local data"},
    
    // PIN Entry
    {"Wprowadz KOD PIN", "Enter PIN code"},
    
    // Processing
    {"WERYFIKACJA", "VERIFICATION"},
    {"Sprawdzanie kodu", "Checking code"},
    {"Rejestracja", "Registration"},
    {"Weryfikacja lokalna...", "Local verification..."},
    
    // Results
    {"WITAJ", "WELCOME"},
    {"DO\nWIDZENIA", "GOOD\nBYE"},
    {"ZLY\nKOD", "WRONG\nCODE"},
    {"Blokada", "Lockout"},
    {"BLAD", "ERROR"},
    {"Brak uprawnien", "No access"},
    {"Sprobuj ponownie", "Try again"},
    {"Zapisano lokalnie", "Saved locally"},
    {"Konto nieaktywne", "Account inactive"},
    
    // Settings
    {"USTAWIENIA", "SETTINGS"},
    {"Zmien kod dostepu", "Change access code"},
    {"Ustawienia API", "API settings"},
    {"Info system", "System info"},
    {"Reset fabryczny", "Factory reset"},
    {"Dotknij cyfre aby wybrac", "Touch number to select"},
    {"Przytrzymaj 3s aby wyjsc", "Hold 3s to exit"},
    {"Nowy kod (11 cyfr):", "New code (11 digits):"},
    {"Dotknij cyfry 0-9", "Touch digits 0-9"},
    {"Backspace: usuwa", "Backspace: delete"},
    {"OK: zapisz nowy kod", "OK: save new code"},
    {"KOD ZMIENIONY", "CODE CHANGED"},
    {"BLAD ZAPISU!", "SAVE ERROR!"},
    {"Nowy adres API:", "New API URL:"},
    {"Aktualny:", "Current:"},
    {"Klawiatura pojawi sie ponizej", "Keyboard will appear below"},
    {"OK: zapisz nowy URL", "OK: save new URL"},
    {"CANCEL: anuluj", "CANCEL: cancel"},
    {"URL ZAPISANY", "URL SAVED"},
    {"Free heap:", "Free heap:"},
    {"Przytrzymaj 5s", "Hold 5s"},
    {"aby potwierdzic", "to confirm"},
    
    // RFID
    {"Karta RFID:", "RFID Card:"},
    
    // Common
    {"IP:", "IP:"},
    {"[ON]", "[ON]"},
    {"[OFF]", "[OFF]"},
    {"OK", "OK"},
    {"Powrot", "Back"}
};

// ===============================================
// TRANSLATION FUNCTIONS
// ===============================================

// Current language (defaults to Polish)
extern Language currentLanguage;

// Get translated string
inline const char* T(TranslationKey key) {
    if (key >= T_KEY_COUNT) return "";
    return translations[key][currentLanguage];
}

// Set language
void i18nSetLanguage(Language lang);

// Get current language
Language i18nGetLanguage();

#endif // I18N_H
