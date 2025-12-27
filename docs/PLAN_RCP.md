# 📋 PLAN APLIKACJI RCP - WERSJA 2.0

## 🔄 ZMIANY WZGLĘDEM WERSJI 1.0
- ❌ Usunięto: WiFiManager z captive portalem
- ✅ Dodano: Pełna konfiguracja WiFi na ekranie TFT
- ✅ Dodano: Klawiatura ekranowa QWERTY
- ✅ Dodano: Pamięć nieulotna NVS/Preferences

---

## 📁 STRUKTURA PLIKÓW

```
TEST100RCP/
├── platformio.ini
├── docs/
│   └── PLAN_RCP.md              ← Ten dokument
├── include/
│   ├── config.h                 # Piny, stałe, timeouty
│   ├── states.h                 # Definicje stanów maszyny
│   ├── ui_theme.h               # Kolory, fonty, rozmiary
│   └── keyboard_layouts.h       # Layout klawiatury QWERTY/numerycznej
├── src/
│   ├── main.cpp                 # Entry point + State Machine
│   ├── hardware/
│   │   ├── display.cpp          # Obsługa TFT ILI9341
│   │   ├── touch.cpp            # Obsługa XPT2046
│   │   ├── rfid.cpp             # Obsługa RC522
│   │   └── camera.cpp           # Obsługa OV2640
│   ├── network/
│   │   ├── wifi_manager.cpp     # Skanowanie, łączenie WiFi
│   │   ├── ftp_client.cpp       # Upload zdjęć
│   │   └── api_client.cpp       # Komunikacja z API
│   ├── storage/
│   │   └── preferences.cpp      # Zapis/odczyt NVS
│   ├── ui/
│   │   ├── screen_boot.cpp      # Ekran startowy
│   │   ├── screen_wifi_list.cpp # Lista sieci WiFi
│   │   ├── screen_keyboard.cpp  # Klawiatura ekranowa
│   │   ├── screen_idle.cpp      # Ekran główny
│   │   ├── screen_pin.cpp       # Wprowadzanie PIN
│   │   ├── screen_processing.cpp# Weryfikacja
│   │   └── screen_result.cpp    # Wynik
│   └── utils/
│       └── helpers.cpp          # Funkcje pomocnicze
└── lib/
    └── README
```

---

## 🖥️ KONFIGURACJA WiFi NA EKRANIE TFT

### FLOW KONFIGURACJI

```
┌─────────────────────────────────────────────────────────────────┐
│                        BOOT SEQUENCE                            │
├─────────────────────────────────────────────────────────────────┤
│ 1. Sprawdź NVS czy są zapisane credentials                     │
│    ├─ TAK → Próba połączenia z zapisaną siecią                 │
│    │         ├─ Sukces → STATE_CONNECTED → STATE_IDLE          │
│    │         └─ Fail   → STATE_WIFI_SETUP                      │
│    └─ NIE → STATE_WIFI_SETUP                                   │
└─────────────────────────────────────────────────────────────────┘
```

---

## 📶 STATE: WIFI_SETUP (Lista sieci)

### Wygląd ekranu (320x240)

```
┌─────────────────────────────────────────────────────────────────┐
│ ░░░░░░░░░░░░░░░ WYBIERZ SIEĆ WiFi ░░░░░░░░░░░░░░░░             │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   ┌─────────────────────────────────────────────┐   ┌───┐      │
│   │ 📶 HomeNetwork_5G              -45 dBm  🔒 │   │ ▲ │      │
│   └─────────────────────────────────────────────┘   └───┘      │
│   ┌─────────────────────────────────────────────┐              │
│   │ 📶 TP-Link_Guest                -62 dBm  🔓 │   ← Selected │
│   └─────────────────────────────────────────────┘              │
│   ┌─────────────────────────────────────────────┐   ┌───┐      │
│   │ 📶 Neighbors_WiFi              -78 dBm  🔒 │   │ ▼ │      │
│   └─────────────────────────────────────────────┘   └───┘      │
│                                                                 │
├─────────────────────────────────────────────────────────────────┤
│   ┌──────────────┐                    ┌──────────────┐         │
│   │   ODŚWIEŻ   │                    │   POŁĄCZ    │         │
│   └──────────────┘                    └──────────────┘         │
└─────────────────────────────────────────────────────────────────┘
```

### Funkcjonalność

| Element | Akcja |
|---------|-------|
| Lista sieci | Wyświetla max 4 widoczne, scrollowanie strzałkami |
| ▲ / ▼ | Przewijanie listy sieci |
| Dotyk na sieć | Zaznaczenie sieci (highlight) |
| ODŚWIEŻ | Ponowny scan WiFi |
| POŁĄCZ | Przejście do klawiatury (jeśli sieć zabezpieczona) lub bezpośrednie połączenie |

### Dane wyświetlane dla sieci

```cpp
struct WiFiNetwork {
    String ssid;           // Nazwa sieci
    int32_t rssi;          // Siła sygnału (-30 = świetny, -90 = słaby)
    bool isSecured;        // Czy wymaga hasła
    wifi_auth_mode_t auth; // Typ zabezpieczenia (WPA2, WPA3, etc.)
};
```

### Ikona siły sygnału

```
RSSI >= -50  →  ████  (Excellent)
RSSI >= -60  →  ███░  (Good)
RSSI >= -70  →  ██░░  (Fair)
RSSI >= -80  →  █░░░  (Weak)
RSSI <  -80  →  ░░░░  (Poor)
```

---

## ⌨️ STATE: WIFI_KEYBOARD (Klawiatura)

### Wygląd ekranu - QWERTY Layout (320x240)

```
┌─────────────────────────────────────────────────────────────────┐
│  Sieć: HomeNetwork_5G                                          │
├─────────────────────────────────────────────────────────────────┤
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ ●●●●●●●●●●●●●●●●                                    ⌫ │   │
│  └─────────────────────────────────────────────────────────┘   │
├─────────────────────────────────────────────────────────────────┤
│ ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                      │
│ │ Q │ W │ E │ R │ T │ Y │ U │ I │ O │ P │                      │
│ ├───┼───┼───┼───┼───┼───┼───┼───┼───┼───┤                      │
│ │ A │ S │ D │ F │ G │ H │ J │ K │ L │ @ │                      │
│ ├───┼───┼───┼───┼───┼───┼───┼───┼───┼───┤                      │
│ │⇧ │ Z │ X │ C │ V │ B │ N │ M │ . │ _ │                      │
│ └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                      │
│ ┌─────┬─────────────────────────────┬─────┬─────┐              │
│ │ 123 │         SPACJA              │USUŃ │  OK │              │
│ └─────┴─────────────────────────────┴─────┴─────┘              │
└─────────────────────────────────────────────────────────────────┘
```

### Wygląd ekranu - Numeryczny/Symbole (po kliknięciu "123")

```
┌─────────────────────────────────────────────────────────────────┐
│  Sieć: HomeNetwork_5G                                          │
├─────────────────────────────────────────────────────────────────┤
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ MyP@ssw0rd123                                       ⌫ │   │
│  └─────────────────────────────────────────────────────────┘   │
├─────────────────────────────────────────────────────────────────┤
│ ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                      │
│ │ 1 │ 2 │ 3 │ 4 │ 5 │ 6 │ 7 │ 8 │ 9 │ 0 │                      │
│ ├───┼───┼───┼───┼───┼───┼───┼───┼───┼───┤                      │
│ │ ! │ @ │ # │ $ │ % │ ^ │ & │ * │ ( │ ) │                      │
│ ├───┼───┼───┼───┼───┼───┼───┼───┼───┼───┤                      │
│ │ - │ + │ = │ [ │ ] │ { │ } │ ; │ : │ ' │                      │
│ └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                      │
│ ┌─────┬─────────────────────────────┬─────┬─────┐              │
│ │ ABC │         SPACJA              │USUŃ │  OK │              │
│ └─────┴─────────────────────────────┴─────┴─────┘              │
└─────────────────────────────────────────────────────────────────┘
```

### Funkcjonalność klawiatury

| Przycisk | Akcja |
|----------|-------|
| Litery A-Z | Dodaje znak do hasła |
| ⇧ (Shift) | Przełącza małe/WIELKIE litery |
| 123 / ABC | Przełącza między QWERTY a numeryczną |
| SPACJA | Dodaje spację |
| ⌫ / USUŃ | Usuwa ostatni znak |
| OK | Zatwierdza hasło → próba połączenia |
| (długi dotyk pola hasła) | Pokazuje/ukrywa hasło |

### Parametry techniczne

```cpp
// Rozmiary przycisków klawiatury (dla 320x240 TFT)
#define KEY_WIDTH        28    // Szerokość klawisza
#define KEY_HEIGHT       32    // Wysokość klawisza
#define KEY_SPACING      2     // Odstęp między klawiszami
#define KEYBOARD_START_Y 100   // Początek Y klawiatury

// Maksymalna długość hasła WiFi
#define WIFI_PASSWORD_MAX_LEN 63

// Layout klawiatury
const char* KEYBOARD_ROW_1 = "QWERTYUIOP";
const char* KEYBOARD_ROW_2 = "ASDFGHJKL@";
const char* KEYBOARD_ROW_3 = "ZXCVBNM._";
const char* KEYBOARD_NUMS_1 = "1234567890";
const char* KEYBOARD_NUMS_2 = "!@#$%^&*()";
const char* KEYBOARD_NUMS_3 = "-+=[]{};:'";
```

---

## 💾 PAMIĘĆ NIEULOTNA (NVS/Preferences)

### Biblioteka ESP32 Preferences

```cpp
#include <Preferences.h>

class StorageManager {
private:
    Preferences preferences;
    
public:
    // Inicjalizacja
    void begin() {
        preferences.begin("rcp_config", false); // false = RW mode
    }
    
    // WiFi Credentials
    void saveWiFiCredentials(String ssid, String password) {
        preferences.putString("wifi_ssid", ssid);
        preferences.putString("wifi_pass", password);
    }
    
    String getWiFiSSID() {
        return preferences.getString("wifi_ssid", "");
    }
    
    String getWiFiPassword() {
        return preferences.getString("wifi_pass", "");
    }
    
    bool hasWiFiCredentials() {
        return preferences.getString("wifi_ssid", "").length() > 0;
    }
    
    // Czyszczenie ustawień
    void clearWiFiCredentials() {
        preferences.remove("wifi_ssid");
        preferences.remove("wifi_pass");
    }
    
    void factoryReset() {
        preferences.clear();
    }
};
```

### Struktura danych w NVS

| Klucz | Typ | Opis | Domyślna wartość |
|-------|-----|------|------------------|
| `wifi_ssid` | String | Nazwa zapisanej sieci | "" |
| `wifi_pass` | String | Hasło do sieci | "" |
| `device_id` | String | Unikalny ID urządzenia | auto-generated |
| `brightness` | uint8_t | Jasność ekranu (0-255) | 200 |
| `timeout_idle` | uint32_t | Timeout wygaszenia (ms) | 30000 |

### Bezpieczeństwo przechowywania

```cpp
// ESP32 NVS jest automatycznie szyfrowany gdy:
// 1. Używamy partycji NVS z szyfrowanie
// 2. Mamy włączone Secure Boot

// Dla prostszej implementacji:
// - Hasło przechowywane plaintext w NVS
// - NVS jest w partycji chronionej
// - Fizyczny dostęp do urządzenia = dostęp do danych
```

---

## 🔄 PEŁNY FLOW KONFIGURACJI WiFi

```
┌─────────────────┐
│   POWER ON      │
└────────┬────────┘
         │
         ▼
┌─────────────────┐
│   Init NVS      │
│   Read Config   │
└────────┬────────┘
         │
         ▼
    ┌────────────┐
    │ Credentials│───── NIE ─────┐
    │   exist?   │               │
    └─────┬──────┘               │
          │                      │
         TAK                     │
          │                      │
          ▼                      │
┌─────────────────┐              │
│ Display:        │              │
│ "Łączenie z..." │              │
│ [SSID]          │              │
└────────┬────────┘              │
         │                       │
         ▼                       │
┌─────────────────┐              │
│  WiFi.begin()   │              │
│  timeout: 10s   │              │
└────────┬────────┘              │
         │                       │
    ┌────┴────┐                  │
    │Connected│                  │
    └────┬────┘                  │
         │                       │
    TAK ─┼─ NIE ─────────────────┤
         │                       │
         ▼                       ▼
┌─────────────────┐    ┌─────────────────┐
│ STATE_CONNECTED │    │ STATE_WIFI_LIST │
│ "Połączono!"    │    │ Skanuj sieci    │
│ (10 sec)        │    │ Wyświetl listę  │
└────────┬────────┘    └────────┬────────┘
         │                      │
         ▼                      │
┌─────────────────┐             │
│   STATE_IDLE    │             │
│   (główny)      │             │
└─────────────────┘             │
                                │
         ┌──────────────────────┘
         │
         ▼
┌─────────────────┐
│ User wybiera    │
│ sieć (touch)    │
└────────┬────────┘
         │
         ▼
    ┌────────────┐
    │  Secured?  │───── NIE ─────┐
    └─────┬──────┘               │
          │                      │
         TAK                     │
          │                      │
          ▼                      │
┌─────────────────┐              │
│STATE_WIFI_KEYB  │              │
│ Wprowadź hasło  │              │
└────────┬────────┘              │
         │                       │
         │ OK pressed            │
         │                       │
         ▼                       ▼
┌─────────────────────────────────┐
│         WiFi.begin()            │
│         timeout: 10s            │
└────────────────┬────────────────┘
                 │
            ┌────┴────┐
            │Connected│
            └────┬────┘
                 │
            TAK ─┼─ NIE
                 │     │
                 ▼     ▼
┌─────────────┐  ┌─────────────┐
│ Save to NVS │  │ Show Error  │
│ preferences │  │ "Złe hasło" │
└──────┬──────┘  └──────┬──────┘
       │                │
       ▼                ▼
┌─────────────┐  ┌─────────────┐
│  CONNECTED  │  │ WIFI_LIST   │
│  (success)  │  │ (try again) │
└─────────────┘  └─────────────┘
```

---

## 🎨 THEME UI (ui_theme.h)

```cpp
// === KOLORY ===
#define COLOR_BG_DARK       0x0000  // Czarny
#define COLOR_BG_LIGHT      0x2104  // Ciemny szary
#define COLOR_TEXT_WHITE    0xFFFF  // Biały
#define COLOR_TEXT_GRAY     0x8410  // Szary
#define COLOR_ACCENT_BLUE   0x04FF  // Niebieski
#define COLOR_ACCENT_GREEN  0x07E0  // Zielony
#define COLOR_ACCENT_RED    0xF800  // Czerwony
#define COLOR_BUTTON_BG     0x2965  // Tło przycisku
#define COLOR_BUTTON_ACTIVE 0x4A69  // Przycisk wciśnięty
#define COLOR_INPUT_BG      0x18C3  // Tło pola input
#define COLOR_BORDER        0x4208  // Obramowanie

// === ROZMIARY FONTÓW ===
#define FONT_SIZE_TITLE     3       // Duży tytuł
#define FONT_SIZE_NORMAL    2       // Normalny tekst
#define FONT_SIZE_SMALL     1       // Mały tekst
#define FONT_SIZE_KEYBOARD  2       // Klawisze klawiatury

// === WYMIARY UI ===
#define SCREEN_WIDTH        320
#define SCREEN_HEIGHT       240
#define HEADER_HEIGHT       30
#define FOOTER_HEIGHT       50
#define BUTTON_HEIGHT       40
#define BUTTON_RADIUS       5
#define INPUT_HEIGHT        35
#define LIST_ITEM_HEIGHT    45
#define PADDING             8
```

---

## 🖥️ AKTUALIZACJA STANÓW MASZYNY

### Nowa lista stanów

```cpp
enum SystemState {
    // Boot & Config
    STATE_BOOT,              // Inicjalizacja hardware
    STATE_WIFI_CONNECTING,   // Próba połączenia z zapisaną siecią
    STATE_WIFI_LIST,         // Lista dostępnych sieci
    STATE_WIFI_KEYBOARD,     // Wprowadzanie hasła WiFi
    STATE_WIFI_ERROR,        // Błąd połączenia
    STATE_CONNECTED,         // Połączenie udane (10s)
    
    // Main Flow
    STATE_IDLE,              // Oczekiwanie na kartę/dotyk
    STATE_PIN_ENTRY,         // Wprowadzanie kodu PIN
    STATE_PROCESSING,        // Weryfikacja (API call)
    STATE_RESULT_SUCCESS,    // Wynik pozytywny
    STATE_RESULT_ERROR,      // Wynik negatywny
    
    // Settings (opcjonalne)
    STATE_SETTINGS           // Menu ustawień
};
```

### Diagram przejść stanów

```
                    ┌──────────────────┐
                    │    STATE_BOOT    │
                    └────────┬─────────┘
                             │
              ┌──────────────┴──────────────┐
              │                             │
       (ma credentials)            (brak credentials)
              │                             │
              ▼                             ▼
    ┌──────────────────┐         ┌──────────────────┐
    │ WIFI_CONNECTING  │         │    WIFI_LIST     │◄───────────┐
    └────────┬─────────┘         └────────┬─────────┘            │
             │                            │                       │
     ┌───────┴───────┐              (wybór sieci)                 │
     │               │                    │                       │
  (sukces)       (timeout)                ▼                       │
     │               │           ┌──────────────────┐             │
     │               │           │  WIFI_KEYBOARD   │────(cancel)─┘
     │               │           └────────┬─────────┘
     │               │                    │
     │               │              (OK pressed)
     │               │                    │
     │               └──────────┬─────────┘
     │                          │
     │                   ┌──────┴──────┐
     │                   │             │
     │                (sukces)      (fail)
     │                   │             │
     │                   │             ▼
     │                   │    ┌──────────────────┐
     │                   │    │   WIFI_ERROR     │───(retry)───┐
     │                   │    └──────────────────┘             │
     │                   │                                     │
     ▼                   ▼                                     │
    ┌──────────────────────────────────────────┐               │
    │              STATE_CONNECTED             │               │
    │          "Połączenie udane" (10s)        │               │
    └────────────────────┬─────────────────────┘               │
                         │                                     │
                         ▼                                     │
    ┌──────────────────────────────────────────┐               │
    │               STATE_IDLE                 │◄──────────────┘
    │     "Przyłóż kartę lub wpisz KOD"        │
    └────────────┬─────────────────┬───────────┘
                 │                 │
           (RFID scan)       (przycisk KOD)
                 │                 │
                 │                 ▼
                 │      ┌──────────────────┐
                 │      │   PIN_ENTRY      │
                 │      │  (11 cyfr)       │
                 │      └────────┬─────────┘
                 │               │
                 └───────┬───────┘
                         │
                         ▼
              ┌──────────────────┐
              │   PROCESSING     │
              │  (photo + API)   │
              └────────┬─────────┘
                       │
               ┌───────┴───────┐
               │               │
            (success)       (error)
               │               │
               ▼               ▼
    ┌────────────────┐  ┌────────────────┐
    │ RESULT_SUCCESS │  │ RESULT_ERROR   │
    │  "Witaj..."    │  │ "Błąd..."      │
    └───────┬────────┘  └───────┬────────┘
            │                   │
            └─────────┬─────────┘
                      │
                      ▼
               (return to IDLE)
```

---

## 📚 BIBLIOTEKI (platformio.ini)

```ini
[env:esp32s3usbotg]
platform = espressif32
board = esp32s3usbotg
framework = arduino

lib_deps = 
    ; Display
    adafruit/Adafruit GFX Library@^1.11.9
    adafruit/Adafruit ILI9341@^1.6.1
    
    ; Touch
    paulstoffregen/XPT2046_Touchscreen@^1.4
    
    ; RFID
    miguelbalboa/MFRC522@^1.4.11
    
    ; Camera
    espressif/esp32-camera@^2.0.4
    
    ; Network & API
    arduino-libraries/ArduinoHttpClient@^0.4.0
    bblanchon/ArduinoJson@^6.21.3
    
    ; FTP
    ldab/ESP32_FTPClient@^1.1.4
    
    ; Storage - BUILT-IN (Preferences)
    ; WiFi - BUILT-IN

build_flags = 
    -DCORE_DEBUG_LEVEL=3
    -DBOARD_HAS_PSRAM
    
monitor_speed = 115200
upload_speed = 921600
```

---

## ✅ CHECKLIST IMPLEMENTACJI

### FAZA 1: Hardware Foundation ✅ UKOŃCZONE
- [x] config.h - wszystkie piny i stałe
- [x] display.cpp - inicjalizacja TFT (z SPI transaction management)
- [x] touch.cpp - kalibracja i odczyt dotyku (4-point calibration)
- [x] Podstawowa maszyna stanów w main.cpp
- [x] rfid.cpp - inicjalizacja RC522 (polling)
- [x] preferences.cpp - NVS storage dla WiFi credentials

### FAZA 2: WiFi Configuration ✅ UKOŃCZONE
- [x] wifi_manager.cpp - skanowanie sieci z sortowaniem RSSI
- [x] screen_wifi_list.cpp - lista sieci z scrollingiem (3 widoczne)
- [x] screen_keyboard.cpp - klawiatura alfabetyczna 4 rzędy (8 znaków/rząd)
- [x] Integracja flow WiFi (LIST → KEYBOARD → CONNECTING → CONNECTED)
- [x] Zapis credentials do NVS po pomyślnym połączeniu
- [x] Graficzny toolbar (odśwież, połącz, strzałki scroll)
- [x] Pole hasła z czerwonymi kropkami
- [x] Podświetlanie ostatnio wciśniętego klawisza (zielony/czerwony)
- [x] Bottom toolbar (▲▼ shift, 123/ABC, _, OK, x)

### FAZA 3: Main Application ✅ UKOŃCZONE
- [x] screen_idle.cpp - ekran główny zintegrowany w main.cpp
  - [x] WiFi status bar (SSID + IP)
  - [x] Sekcja RFID z ikoną karty
  - [x] Przycisk "Wprowadź KOD" z ikoną klawiatury
  - [x] Wyświetlanie odczytanego UID (pełna szerokość, czarny tekst na zielonym tle)
  - [x] Automatyczne dzielenie długich kodów NFC na 2 linie
- [x] rfid.cpp - czytnik RFID (polling + wyświetlanie UID przez 2s)
- [x] screen_pin.cpp - klawiatura numeryczna PIN (11 cyfr)
  - [x] 2 rzędy × 5 przycisków (0-9)
  - [x] Przycisk usuwania (X) po prawej stronie
  - [x] Kod widoczny podczas wpisywania
  - [x] Auto-powrót do IDLE po 5s bez interakcji
- [x] camera.cpp - robienie zdjęć OV2640

### FAZA 4: Backend Integration 🔄 W TRAKCIE
- [x] camera.cpp - robienie zdjęć OV2640
    - [x] Inicjalizacja kamery (ESP32-S3-EYE piny)
    - [x] Funkcja cameraTakePhoto() → buffer
    - [x] Funkcja cameraGetBuffer() → pointer + size
    - [x] Obsługa błędów kamery
- [x] ftp_client.cpp - upload zdjęć na serwer2561389.home.pl
    - [x] Funkcja ftpUploadPhoto(buffer, size, filename)
    - [x] Retry logic (3 próby) - już zaimplementowane w kodzie
    - [x] Obsługa błędów FTP (CWD/MKD)
- [x] api_client.cpp - weryfikacja z www.promirbud.eu/faktury/api.php
    - [x] POST JSON (uid/pin/filename)
    - [x] Parsowanie odpowiedzi JSON (ArduinoJson)
    - [x] Struktura APIResponse (success, name, message, code)
    - [x] Retry logic (3 próby z 1s delay)
- [ ] screen_processing.cpp - animacja weryfikacji
    - [ ] Funkcja displayDrawSpinner() (obrotowy spinner)
    - [ ] Statusy: "Robię zdjęcie..." → "Wysyłanie..." → "Weryfikacja..."
    - [ ] Update co 100ms
- [ ] screen_result.cpp - wynik (success/error)
    - [ ] Success: zielone tło, checkmark, "Witaj [Name]!", godziny pracy
    - [ ] Error: czerwone tło, X icon, "Brak dostępu", komunikat błędu
    - [ ] Auto-powrót do IDLE po 5s

### FAZA 5: Polish ✅ UKOŃCZONE
- [ ] Animacje przejść między stanami
- [x] Obsługa błędów i retry logic
- [x] Timeouty dla wszystkich stanów
- [ ] Testy end-to-end na urządzeniu

---

## � OBSŁUGA BŁĘDÓW I RETRY LOGIC

### Retry Mechanizmy

#### WiFi Connection
- **Max retries:** 3 próby (WIFI_MAX_RETRIES)
- **Delay między próbami:** 2s (WIFI_RETRY_DELAY_MS)
- **Timeout pojedynczej próby:** 10s (WIFI_TIMEOUT_MS)
- **Zachowanie:** Jeśli wszystkie próby zawiodą → STATE_WIFI_ERROR

#### FTP Upload
- **Max retries:** 3 próby (FTP_MAX_RETRIES w ftp_client.cpp)
- **Timeout połączenia:** 10s (FTP_CONNECT_TIMEOUT_MS)
- **Timeout transferu danych:** 10s (FTP_DATA_CONNECT_TIMEOUT_MS)
- **Zachowanie:** Retry przy connection failure, kontynuacja bez zdjęcia jeśli upload zawiedzie

#### API Calls
- **Max retries:** 3 próby (API_MAX_RETRIES)
- **Delay między próbami:** 1s (API_RETRY_DELAY_MS)
- **Timeout pojedynczego requestu:** 5s (API_TIMEOUT_MS)
- **Retry przy:**
  - HTTP errors (statusCode <= 0)
  - JSON parse errors
  - Nieznany status API (różny od "success" lub "denied")
- **Brak retry przy:**
  - Valid response (success/denied) - natychmiastowe przetworzenie

### Timeouty Stanów

| Stan | Timeout | Akcja po timeout |
|------|---------|------------------|
| STATE_WIFI_CONNECTING | 10s | → STATE_WIFI_ERROR |
| STATE_WIFI_KEYBOARD | 30s | → STATE_WIFI_LIST |
| STATE_WIFI_ERROR | 5s | → STATE_WIFI_LIST |
| STATE_CONNECTED | 10s | → STATE_IDLE |
| STATE_IDLE | 30s keepalive check | → STATE_WIFI_ERROR jeśli WiFi spadło |
| STATE_PIN_ENTRY | 5s bez interakcji | → STATE_IDLE |
| STATE_PROCESSING | 15s | → STATE_RESULT_ERROR z "Timeout" |
| STATE_RESULT_SUCCESS | 2s | → STATE_IDLE |
| STATE_RESULT_ERROR | 2s | → STATE_IDLE |

### Obsługa Błędów WiFi
- **Sprawdzanie przed API call:** Weryfikacja połączenia przed STATE_PROCESSING
- **Keepalive w IDLE:** Co 30s sprawdzenie wifiIsConnected()
- **Auto-reconnect przy rozłączeniu:**
  - Co 5s skanowanie w poszukiwaniu zapisanej sieci (niewidoczne dla użytkownika)
  - Automatyczna próba połączenia gdy sieć jest widoczna
  - Max 3 próby auto-reconnect
  - Po 3 nieudanych próbach (złe hasło) → wyłączenie auto-reconnect, przejście do STATE_WIFI_LIST
  - Reset licznika gdy użytkownik manualnie wybierze sieć
  - Przycisk "ZMIEŃ SIEĆ" pozwala pominąć auto-reconnect
- **Zachowanie credentials:** Zapisane w NVS, dostępne po restarcie
- **Ochrona przed pętlą:** Błędne hasło nie powoduje nieskończonych prób połączenia

---

## �🔧 RESET DO USTAWIEŃ FABRYCZNYCH

### Metoda 1: Długie przytrzymanie przy starcie
```cpp
void checkFactoryReset() {
    // Podczas boot sprawdź czy ekran jest dotknięty przez 5 sekund
    unsigned long touchStart = millis();
    while (touch.isTouched()) {
        if (millis() - touchStart > 5000) {
            storage.factoryReset();
            ESP.restart();
        }
    }
}
```

### Metoda 2: Przycisk w Settings (opcjonalnie)
- Długie przytrzymanie przycisku "KOD" w IDLE → menu Settings
- W Settings opcja "Reset ustawień"

---

## 📝 PYTANIA DO DECYZJI

1. **Timeout klawiatury** - ile sekund nieaktywności zanim wrócimy do listy sieci?
2. **Pokazywanie hasła** - czy domyślnie maskować (●●●) czy pokazywać?
3. **Limit prób połączenia** - ile razy próbować przy błędnym haśle?
4. **Dźwięk** - czy dodać buzzer na kliknięcia?
5. **Jasność ekranu** - czy automatycznie ściemniać po timeout?

---

## 📌 NASTĘPNE KROKI

Po zatwierdzeniu planu:
1. Utworzę strukturę folderów i plików
2. Zacznę od `config.h` i podstawowego `main.cpp`
3. Zaimplementuję ekran klawiatury QWERTY
4. Dodam logikę skanowania WiFi i zapisywania do NVS

**Czy plan jest zgodny z oczekiwaniami?**
