# Plan Implementacji: Tryb Offline z Kartą SD i SQLite

**Data:** 27 grudnia 2025  
**Projekt:** RCP v2 - Rejestracja Czasu Pracy  
**Cel:** Dodanie autonomicznego trybu offline z lokalną bazą danych SQLite na karcie SD

---

## 1. Podsumowanie Funkcjonalności

System RCP zostanie rozszerzony o tryb offline, który umożliwi:
- **Autentykację użytkowników** bez połączenia internetowego (RFID + PIN)
- **Lokalne przechowywanie danych** użytkowników i zdarzeń w bazie SQLite
- **Rejestrację zdarzeń** (wejście/wyjście) na karcie SD
- **Zapis zdjęć** lokalnie na SD card
- **Automatyczną synchronizację** z serwerem po przywróceniu WiFi

### Zalety
- ✅ Autonomiczność - urządzenie działa bez sieci
- ✅ Niezawodność - brak utraty danych przy awarii WiFi
- ✅ Szybkość - lokalna autentykacja (bez opóźnień sieciowych)
- ✅ Bezpieczeństwo - backup danych na SD card

---

## 2. Architektura Systemu

### 2.1 Struktura Plików na Karcie SD

```
/sdcard/
├── rcp_offline.db          # Baza SQLite
├── photos/                 # Katalog zdjęć
│   ├── 20251227_120530_04_78_59_60.jpg
│   ├── 20251227_125612_04_B0_A1_6F.jpg
│   └── ...
└── config/                 # Opcjonalnie: pliki konfiguracyjne
    └── users.csv           # Import użytkowników
```

### 2.2 Schemat Bazy Danych SQLite

#### Tabela: `users`
```sql
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    id_pracownika INTEGER NOT NULL UNIQUE,
    name TEXT NOT NULL,
    rfid_tag_1 TEXT,
    rfid_tag_2 TEXT,
    rfid_tag_3 TEXT,
    pin TEXT,
    is_active INTEGER DEFAULT 1,
    created_at INTEGER DEFAULT (strftime('%s', 'now')),
    updated_at INTEGER DEFAULT (strftime('%s', 'now'))
);

CREATE INDEX idx_rfid_tag_1 ON users(rfid_tag_1);
CREATE INDEX idx_rfid_tag_2 ON users(rfid_tag_2);
CREATE INDEX idx_rfid_tag_3 ON users(rfid_tag_3);
CREATE INDEX idx_pin ON users(pin);
CREATE INDEX idx_id_pracownika ON users(id_pracownika);
```

**Przykładowe dane:**
```sql
INSERT INTO users (id_pracownika, name, rfid_tag_1, rfid_tag_2, pin) VALUES
(12, 'Jan Kowalski', '04 78 59 60 B8 2A 81', '04 B0 A1 6F BA 2A 81', '88080703299'),
(15, 'Anna Nowak', '04 AB CD EF 12 34 56', NULL, '12345678901');
```

#### Tabela: `events`
```sql
CREATE TABLE IF NOT EXISTS events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    id_pracownika INTEGER NOT NULL,
    timestamp INTEGER NOT NULL,
    event_type TEXT NOT NULL,           -- 'WEJSCIE', 'WYJSCIE'
    auth_method TEXT NOT NULL,          -- 'RFID', 'PIN'
    auth_identifier TEXT NOT NULL,      -- UID lub PIN użyty
    photo_path TEXT,                    -- Ścieżka do zdjęcia
    is_synced INTEGER DEFAULT 0,        -- 0 = nie zsynchronizowane, 1 = zsynchronizowane
    sync_timestamp INTEGER,             -- Kiedy zsynchronizowano
    created_at INTEGER DEFAULT (strftime('%s', 'now'))
);

CREATE INDEX idx_is_synced ON events(is_synced);
CREATE INDEX idx_timestamp ON events(timestamp);
CREATE INDEX idx_id_pracownika_events ON events(id_pracownika);
```

#### Tabela: `sync_log` (opcjonalnie)
```sql
CREATE TABLE IF NOT EXISTS sync_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    event_id INTEGER NOT NULL,
    sync_status TEXT NOT NULL,          -- 'SUCCESS', 'FAILED'
    error_message TEXT,
    synced_at INTEGER DEFAULT (strftime('%s', 'now')),
    FOREIGN KEY (event_id) REFERENCES events(id)
);
```

### 2.3 Schemat Blokowy Systemu

```
┌─────────────────────────────────────────────────────────────┐
│                      BOOT SEQUENCE                          │
│  Sprawdź NVS: offline_mode flag                             │
└────────────────────┬────────────────────────────────────────┘
                     │
          ┌──────────┴──────────┐
          │                     │
     ONLINE MODE           OFFLINE MODE
          │                     │
          ▼                     ▼
┌──────────────────┐    ┌──────────────────────┐
│ WiFi Connection  │    │ SD Card Init         │
│ API Validation   │    │ SQLite Open          │
│ FTP Upload       │    │ Load User DB         │
└──────────────────┘    └──────┬───────────────┘
                               │
                               ▼
                    ┌──────────────────────────┐
                    │   IDLE (Offline Mode)    │
                    │  • RFID/PIN Scan         │
                    │  • Query Local SQLite    │
                    │  • Log Event             │
                    │  • Save Photo to SD      │
                    └────────┬─────────────────┘
                             │
                             │ (WiFi Available?)
                             ▼
                    ┌──────────────────────────┐
                    │  Background Sync Task    │
                    │  • Upload Photos (FTP)   │
                    │  • Send Events (API)     │
                    │  • Update is_synced flag │
                    └──────────────────────────┘
```

---

## 3. Implementacja Krok po Kroku

### Krok 1: Konfiguracja Sprzętowa - Karta SD

**Pliki do modyfikacji:**
- `include/config.h`
- `platformio.ini`
- `src/main.cpp`

**Działania:**

1. **Dodaj piny SD Card do `config.h`:**
```cpp
// SD Card (SD_MMC 4-bit mode)
#define SD_MMC_CMD      14
#define SD_MMC_CLK      48
#define SD_MMC_D0       47
#define SD_MMC_D1       45
#define SD_MMC_D2       46
#define SD_MMC_D3       3

// SD Card Configuration
#define SD_MOUNT_POINT  "/sdcard"
#define SD_MAX_FILES    5
```

2. **Dodaj bibliotekę SQLite do `platformio.ini`:**
```ini
lib_deps = 
    ; ... existing libraries ...
    siara-cc/esp32_arduino_sqlite3_lib @ ^2.4
```

3. **Inicjalizacja SD Card w `main.cpp`:**
```cpp
#include <SD_MMC.h>

bool initSDCard() {
    DEBUG_PRINTLN("Initializing SD Card (4-bit SD_MMC)...");
    
    if (!SD_MMC.begin(SD_MOUNT_POINT, false)) {
        DEBUG_PRINTLN("ERROR: SD Card Mount Failed");
        return false;
    }
    
    uint8_t cardType = SD_MMC.cardType();
    if (cardType == CARD_NONE) {
        DEBUG_PRINTLN("ERROR: No SD card attached");
        return false;
    }
    
    uint64_t cardSize = SD_MMC.cardSize() / (1024 * 1024);
    DEBUG_PRINTF("SD Card Size: %lluMB\n", cardSize);
    DEBUG_PRINTF("SD Card Type: %s\n", 
        cardType == CARD_MMC ? "MMC" : 
        cardType == CARD_SD ? "SDSC" : 
        cardType == CARD_SDHC ? "SDHC" : "UNKNOWN");
    
    // Utwórz katalogi
    if (!SD_MMC.exists("/rcp")) {
        SD_MMC.mkdir("/rcp");
    }
    if (!SD_MMC.exists("/rcp/photos")) {
        SD_MMC.mkdir("/rcp/photos");
    }
    
    return true;
}
```

**Estymacja czasu:** 4-6 godzin  
**Priorty:** Wysoki  
**Zależności:** Brak

---

### Krok 2: Moduł Bazy Danych SQLite

**Pliki do stworzenia:**
- `include/database/offline_db.h`
- `src/database/offline_db.cpp`

**Działania:**

1. **Nagłówek `offline_db.h`:**
```cpp
#ifndef OFFLINE_DB_H
#define OFFLINE_DB_H

#include <Arduino.h>
#include <sqlite3.h>

// Struktury danych
struct UserRecord {
    int id_pracownika;
    String name;
    String rfid_tag_1;
    String rfid_tag_2;
    String rfid_tag_3;
    String pin;
    bool is_active;
};

struct EventRecord {
    int id;
    int id_pracownika;
    unsigned long timestamp;
    String event_type;      // "WEJSCIE", "WYJSCIE"
    String auth_method;     // "RFID", "PIN"
    String auth_identifier;
    String photo_path;
    bool is_synced;
};

// Funkcje inicjalizacji
bool offlineDBInit();
void offlineDBClose();
bool offlineDBIsOpen();

// Operacje na użytkownikach
bool offlineDBCreateTables();
bool offlineDBAddUser(const UserRecord& user);
bool offlineDBFindUserByRFID(const String& uid, UserRecord& outUser);
bool offlineDBFindUserByPIN(const String& pin, UserRecord& outUser);
int offlineDBGetUserCount();
bool offlineDBClearUsers();

// Operacje na zdarzeniach
bool offlineDBLogEvent(const EventRecord& event);
int offlineDBGetUnsyncedCount();
bool offlineDBGetUnsyncedEvents(EventRecord* outEvents, int maxCount, int& outCount);
bool offlineDBMarkEventSynced(int eventId);

// Narzędzia
bool offlineDBImportUsersFromCSV(const String& csvPath);
String offlineDBGetLastError();
void offlineDBPrintStats();

#endif
```

2. **Implementacja `offline_db.cpp`:**
```cpp
#include "database/offline_db.h"
#include "config.h"
#include <SD_MMC.h>

#define DB_PATH "/sdcard/rcp_offline.db"

static sqlite3 *db = nullptr;
static String lastError = "";

// Callback dla błędów
static int errorCallback(void *notUsed, int argc, char **argv, char **colName) {
    return 0;
}

bool offlineDBInit() {
    DEBUG_PRINTLN("Initializing SQLite database...");
    
    int rc = sqlite3_open(DB_PATH, &db);
    if (rc != SQLITE_OK) {
        lastError = String("Cannot open database: ") + sqlite3_errmsg(db);
        DEBUG_PRINTLN(lastError);
        sqlite3_close(db);
        db = nullptr;
        return false;
    }
    
    // Optymalizacja wydajności
    sqlite3_exec(db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "PRAGMA cache_size=-2000;", nullptr, nullptr, nullptr);  // 2MB cache
    sqlite3_exec(db, "PRAGMA synchronous=NORMAL;", nullptr, nullptr, nullptr);
    
    DEBUG_PRINTLN("SQLite database opened successfully");
    
    // Utwórz tabele
    if (!offlineDBCreateTables()) {
        return false;
    }
    
    return true;
}

bool offlineDBCreateTables() {
    char *errMsg = nullptr;
    
    // Tabela users
    const char *sql_users = 
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "id_pracownika INTEGER NOT NULL UNIQUE, "
        "name TEXT NOT NULL, "
        "rfid_tag_1 TEXT, "
        "rfid_tag_2 TEXT, "
        "rfid_tag_3 TEXT, "
        "pin TEXT, "
        "is_active INTEGER DEFAULT 1, "
        "created_at INTEGER DEFAULT (strftime('%s', 'now')), "
        "updated_at INTEGER DEFAULT (strftime('%s', 'now'))"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_rfid_tag_1 ON users(rfid_tag_1);"
        "CREATE INDEX IF NOT EXISTS idx_rfid_tag_2 ON users(rfid_tag_2);"
        "CREATE INDEX IF NOT EXISTS idx_rfid_tag_3 ON users(rfid_tag_3);"
        "CREATE INDEX IF NOT EXISTS idx_pin ON users(pin);"
        "CREATE INDEX IF NOT EXISTS idx_id_pracownika ON users(id_pracownika);";
    
    int rc = sqlite3_exec(db, sql_users, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        lastError = String("SQL error: ") + errMsg;
        DEBUG_PRINTLN(lastError);
        sqlite3_free(errMsg);
        return false;
    }
    
    // Tabela events
    const char *sql_events = 
        "CREATE TABLE IF NOT EXISTS events ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "id_pracownika INTEGER NOT NULL, "
        "timestamp INTEGER NOT NULL, "
        "event_type TEXT NOT NULL, "
        "auth_method TEXT NOT NULL, "
        "auth_identifier TEXT NOT NULL, "
        "photo_path TEXT, "
        "is_synced INTEGER DEFAULT 0, "
        "sync_timestamp INTEGER, "
        "created_at INTEGER DEFAULT (strftime('%s', 'now'))"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_is_synced ON events(is_synced);"
        "CREATE INDEX IF NOT EXISTS idx_timestamp ON events(timestamp);"
        "CREATE INDEX IF NOT EXISTS idx_id_pracownika_events ON events(id_pracownika);";
    
    rc = sqlite3_exec(db, sql_events, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        lastError = String("SQL error: ") + errMsg;
        DEBUG_PRINTLN(lastError);
        sqlite3_free(errMsg);
        return false;
    }
    
    DEBUG_PRINTLN("Database tables created successfully");
    return true;
}

bool offlineDBFindUserByRFID(const String& uid, UserRecord& outUser) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "SELECT id_pracownika, name, rfid_tag_1, rfid_tag_2, rfid_tag_3, pin, is_active "
                      "FROM users WHERE (rfid_tag_1=? OR rfid_tag_2=? OR rfid_tag_3=?) AND is_active=1;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, uid.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, uid.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, uid.c_str(), -1, SQLITE_TRANSIENT);
    
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        outUser.id_pracownika = sqlite3_column_int(stmt, 0);
        outUser.name = String((const char*)sqlite3_column_text(stmt, 1));
        outUser.rfid_tag_1 = sqlite3_column_text(stmt, 2) ? 
            String((const char*)sqlite3_column_text(stmt, 2)) : "";
        outUser.rfid_tag_2 = sqlite3_column_text(stmt, 3) ? 
            String((const char*)sqlite3_column_text(stmt, 3)) : "";
        outUser.rfid_tag_3 = sqlite3_column_text(stmt, 4) ? 
            String((const char*)sqlite3_column_text(stmt, 4)) : "";
        outUser.pin = sqlite3_column_text(stmt, 5) ? 
            String((const char*)sqlite3_column_text(stmt, 5)) : "";
        outUser.is_active = sqlite3_column_int(stmt, 6) == 1;
        found = true;
    }
    
    sqlite3_finalize(stmt);
    return found;
}

bool offlineDBLogEvent(const EventRecord& event) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "INSERT INTO events (id_pracownika, timestamp, event_type, auth_method, "
                      "auth_identifier, photo_path, is_synced) VALUES (?, ?, ?, ?, ?, ?, 0);";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_int(stmt, 1, event.id_pracownika);
    sqlite3_bind_int64(stmt, 2, event.timestamp);
    sqlite3_bind_text(stmt, 3, event.event_type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, event.auth_method.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, event.auth_identifier.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, event.photo_path.c_str(), -1, SQLITE_TRANSIENT);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        lastError = String("Insert failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    return true;
}

int offlineDBGetUnsyncedCount() {
    if (!db) return 0;
    
    sqlite3_stmt *stmt;
    const char *sql = "SELECT COUNT(*) FROM events WHERE is_synced=0;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) return 0;
    
    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    
    sqlite3_finalize(stmt);
    return count;
}

void offlineDBClose() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
        DEBUG_PRINTLN("SQLite database closed");
    }
}

String offlineDBGetLastError() {
    return lastError;
}
```

**Estymacja czasu:** 8-12 godzin  
**Priorytet:** Wysoki  
**Zależności:** Krok 1 (SD Card)

---

### Krok 3: Rozszerzenie NVS Storage o Tryb Offline

**Pliki do modyfikacji:**
- `include/storage.h`
- `src/storage.cpp`

**Działania:**

1. **Dodaj definicje do `storage.h`:**
```cpp
// Offline Mode Settings
bool storageSetOfflineMode(bool enabled);
bool storageGetOfflineMode();
void storageSetSyncPending(int count);
int storageGetSyncPending();
void storageSetLastSyncTime(unsigned long timestamp);
unsigned long storageGetLastSyncTime();
```

2. **Implementacja w `storage.cpp`:**
```cpp
#define NVS_KEY_OFFLINE_MODE     "offline_mode"
#define NVS_KEY_SYNC_PENDING     "sync_pending"
#define NVS_KEY_LAST_SYNC        "last_sync"

bool storageSetOfflineMode(bool enabled) {
    if (!prefs.begin(NVS_NAMESPACE, false)) return false;
    prefs.putBool(NVS_KEY_OFFLINE_MODE, enabled);
    prefs.end();
    DEBUG_PRINTF("Offline mode set to: %d\n", enabled);
    return true;
}

bool storageGetOfflineMode() {
    if (!prefs.begin(NVS_NAMESPACE, true)) return false;
    bool mode = prefs.getBool(NVS_KEY_OFFLINE_MODE, false);  // Default: online
    prefs.end();
    return mode;
}

void storageSetSyncPending(int count) {
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    prefs.putInt(NVS_KEY_SYNC_PENDING, count);
    prefs.end();
}

int storageGetSyncPending() {
    if (!prefs.begin(NVS_NAMESPACE, true)) return 0;
    int count = prefs.getInt(NVS_KEY_SYNC_PENDING, 0);
    prefs.end();
    return count;
}

void storageSetLastSyncTime(unsigned long timestamp) {
    if (!prefs.begin(NVS_NAMESPACE, false)) return;
    prefs.putULong(NVS_KEY_LAST_SYNC, timestamp);
    prefs.end();
}

unsigned long storageGetLastSyncTime() {
    if (!prefs.begin(NVS_NAMESPACE, true)) return 0;
    unsigned long ts = prefs.getULong(NVS_KEY_LAST_SYNC, 0);
    prefs.end();
    return ts;
}
```

**Estymacja czasu:** 2-3 godziny  
**Priorytet:** Średni  
**Zależności:** Brak

---

### Krok 4: Ekran Wyboru Trybu przy Starcie

**Pliki do modyfikacji:**
- `include/types.h` (dodaj nowy stan)
- `src/main.cpp` (nowy ekran + logika)

**Działania:**

1. **Dodaj nowy stan w `types.h`:**
```cpp
enum SystemState {
    STATE_BOOT,
    STATE_MODE_SELECTION,      // NOWY STAN
    STATE_WIFI_LIST,
    // ... pozostałe stany
};
```

2. **Ekran wyboru w `main.cpp`:**
```cpp
// Globalne zmienne
static unsigned long modeSelectionStartTime = 0;
static int selectedModeIndex = 0;  // 0=ONLINE, 1=OFFLINE

void handleStateModeSelection() {
    if (g_ctx.needsRedraw) {
        displayClear(COLOR_BG_DARK);
        
        // Nagłówek
        displayDrawText(120, 20, "WYBÓR TRYBU", COLOR_WHITE, 2);
        displayDrawLine(20, 45, 300, 45, COLOR_ACCENT);
        
        // Opcja 1: ONLINE MODE
        int y1 = 70;
        uint16_t color1 = (selectedModeIndex == 0) ? COLOR_SUCCESS : COLOR_TEXT_DIM;
        displayFillRect(30, y1, 260, 50, (selectedModeIndex == 0) ? COLOR_ACCENT : COLOR_BG_MEDIUM);
        displayDrawText(50, y1 + 10, "ONLINE MODE", color1, 2);
        displayDrawText(50, y1 + 30, "Wymaga WiFi + Internet", color1, 1);
        
        // Opcja 2: OFFLINE MODE
        int y2 = 135;
        uint16_t color2 = (selectedModeIndex == 1) ? COLOR_SUCCESS : COLOR_TEXT_DIM;
        displayFillRect(30, y2, 260, 50, (selectedModeIndex == 1) ? COLOR_ACCENT : COLOR_BG_MEDIUM);
        displayDrawText(50, y2 + 10, "OFFLINE MODE", color2, 2);
        displayDrawText(50, y2 + 30, "Karta SD + Lokalna baza", color2, 1);
        
        // Instrukcje
        displayDrawText(40, 200, "Dotknij aby wybrac", COLOR_TEXT_DIM, 1);
        displayDrawText(40, 215, "Przytrzymaj (5s) aby zmienic", COLOR_TEXT_DIM, 1);
        
        g_ctx.needsRedraw = false;
    }
    
    // Obsługa dotyku - przełączanie między opcjami
    if (touchWasTapped()) {
        int x, y;
        touchGetLastTouch(x, y);
        
        if (y >= 70 && y <= 120) {
            selectedModeIndex = 0;  // ONLINE
            g_ctx.needsRedraw = true;
        } else if (y >= 135 && y <= 185) {
            selectedModeIndex = 1;  // OFFLINE
            g_ctx.needsRedraw = true;
        }
    }
    
    // Obsługa długiego przycisku - zatwierdzenie wyboru
    static bool longPressActive = false;
    static unsigned long longPressStart = 0;
    
    if (touchIsPressed()) {
        if (!longPressActive) {
            longPressActive = true;
            longPressStart = millis();
        }
        
        unsigned long pressDuration = millis() - longPressStart;
        
        // Wizualizacja postępu (5s)
        if (pressDuration < 5000) {
            int progress = map(pressDuration, 0, 5000, 0, 220);
            displayFillRect(50, 230, progress, 10, COLOR_SUCCESS);
        }
        
        // Po 5 sekundach - zatwierdzenie
        if (pressDuration >= 5000) {
            bool offlineMode = (selectedModeIndex == 1);
            storageSetOfflineMode(offlineMode);
            
            buzzerBeep(200);
            delay(100);
            buzzerBeep(200);
            
            if (offlineMode) {
                // Przejdź do inicjalizacji SD/SQLite
                g_ctx.changeState(STATE_OFFLINE_INIT);
            } else {
                // Przejdź do WiFi
                g_ctx.changeState(STATE_WIFI_LIST);
            }
            
            longPressActive = false;
        }
    } else {
        if (longPressActive) {
            longPressActive = false;
            g_ctx.needsRedraw = true;  // Odśwież ekran po puszczeniu
        }
    }
}
```

3. **Modyfikacja `handleStateBoot()`:**
```cpp
void handleStateBoot() {
    // Sprawdź czy tryb został już wcześniej wybrany
    bool hasOfflineModeSetting = prefs.isKey("offline_mode");
    
    if (!hasOfflineModeSetting) {
        // Pierwszy start - pokaż ekran wyboru
        g_ctx.changeState(STATE_MODE_SELECTION);
        return;
    }
    
    bool offlineMode = storageGetOfflineMode();
    
    if (offlineMode) {
        g_ctx.changeState(STATE_OFFLINE_INIT);
    } else {
        // Istniejący flow WiFi
        if (storageHasWiFiCredentials()) {
            g_ctx.changeState(STATE_WIFI_CONNECTING);
        } else {
            g_ctx.changeState(STATE_WIFI_LIST);
        }
    }
}
```

**Estymacja czasu:** 4-6 godzin  
**Priorytet:** Wysoki  
**Zależności:** Krok 3 (NVS)

---

### Krok 5: Autentykacja Offline

**Pliki do modyfikacji:**
- `src/main.cpp` (logika autentykacji)

**Działania:**

1. **Dodaj nowy stan `STATE_OFFLINE_INIT`:**
```cpp
void handleStateOfflineInit() {
    if (g_ctx.needsRedraw) {
        displayClear(COLOR_BG_DARK);
        displayDrawText(60, 100, "TRYB OFFLINE", COLOR_SUCCESS, 2);
        displayDrawText(80, 130, "Inicjalizacja...", COLOR_TEXT_DIM, 1);
        g_ctx.needsRedraw = false;
    }
    
    // Inicjalizuj SD Card
    if (!initSDCard()) {
        displayDrawText(60, 160, "BLAD: Brak karty SD!", COLOR_ERROR, 1);
        delay(3000);
        g_ctx.changeState(STATE_MODE_SELECTION);
        return;
    }
    
    // Inicjalizuj SQLite
    if (!offlineDBInit()) {
        displayDrawText(60, 160, "BLAD: Baza danych!", COLOR_ERROR, 1);
        delay(3000);
        g_ctx.changeState(STATE_MODE_SELECTION);
        return;
    }
    
    // Sprawdź liczbę użytkowników
    int userCount = offlineDBGetUserCount();
    int unsyncedCount = offlineDBGetUnsyncedCount();
    
    displayDrawText(60, 160, "Uzytkownicy: " + String(userCount), COLOR_SUCCESS, 1);
    displayDrawText(60, 180, "Niezsynchronizowane: " + String(unsyncedCount), COLOR_WARNING, 1);
    delay(2000);
    
    // Przejdź do IDLE
    g_ctx.changeState(STATE_IDLE);
}
```

2. **Modyfikacja `handleStateProcessing()` - Offline Authentication:**
```cpp
void handleStateProcessing() {
    if (g_ctx.needsRedraw) {
        displayClear(COLOR_BG_DARK);
        displayDrawText(100, 100, "WERYFIKACJA", COLOR_TEXT_NORMAL, 2);
        displayDrawText(100, 130, "Proszę czekać...", COLOR_TEXT_DIM, 1);
        g_ctx.needsRedraw = false;
    }
    
    // Sprawdź tryb
    bool offlineMode = storageGetOfflineMode();
    
    if (offlineMode) {
        // ===== TRYB OFFLINE =====
        handleOfflineAuthentication();
    } else {
        // ===== TRYB ONLINE (istniejący kod) =====
        handleOnlineAuthentication();
    }
}

void handleOfflineAuthentication() {
    UserRecord user;
    bool found = false;
    String eventType = "NIEZNANY";
    
    // Wyszukaj użytkownika w bazie
    if (g_ctx.authData.method == AUTH_RFID) {
        found = offlineDBFindUserByRFID(g_ctx.authData.uid, user);
    } else if (g_ctx.authData.method == AUTH_PIN) {
        found = offlineDBFindUserByPIN(g_ctx.authData.pin, user);
    }
    
    if (!found) {
        // Nieznany użytkownik
        g_ctx.apiResponse.success = false;
        g_ctx.apiResponse.name = "";
        g_ctx.apiResponse.message = "Nieznany identyfikator";
        g_ctx.apiResponse.type = "";
        g_ctx.changeState(STATE_RESULT_ERROR);
        return;
    }
    
    // Użytkownik znaleziony - określ typ zdarzenia
    // Prosty algorytm: sprawdź ostatnie zdarzenie użytkownika
    EventRecord lastEvent;
    if (offlineDBGetLastUserEvent(user.id_pracownika, lastEvent)) {
        eventType = (lastEvent.event_type == "WEJSCIE") ? "WYJSCIE" : "WEJSCIE";
    } else {
        eventType = "WEJSCIE";  // Pierwszy raz - zakładamy wejście
    }
    
    // Zrób zdjęcie i zapisz na SD
    String photoPath = "";
    if (cameraIsAvailable()) {
        uint8_t* photoBuffer = nullptr;
        size_t photoSize = 0;
        
        if (cameraCapture(photoBuffer, photoSize)) {
            // Nazwa pliku: YYYYMMDD_HHMMSS_UID.jpg
            String filename = "/rcp/photos/";
            filename += String(millis() / 1000);  // Timestamp jako nazwa
            filename += "_";
            filename += String(user.id_pracownika);
            filename += ".jpg";
            
            File file = SD_MMC.open(filename.c_str(), FILE_WRITE);
            if (file) {
                file.write(photoBuffer, photoSize);
                file.close();
                photoPath = filename;
                DEBUG_PRINTF("Photo saved: %s\n", filename.c_str());
            }
            
            free(photoBuffer);
        }
    }
    
    // Zapisz zdarzenie do bazy
    EventRecord event;
    event.id_pracownika = user.id_pracownika;
    event.timestamp = millis() / 1000;
    event.event_type = eventType;
    event.auth_method = (g_ctx.authData.method == AUTH_RFID) ? "RFID" : "PIN";
    event.auth_identifier = (g_ctx.authData.method == AUTH_RFID) ? 
        g_ctx.authData.uid : g_ctx.authData.pin;
    event.photo_path = photoPath;
    event.is_synced = false;
    
    if (!offlineDBLogEvent(event)) {
        DEBUG_PRINTLN("ERROR: Failed to log event");
    }
    
    // Aktualizuj licznik niezsynchronizowanych
    int unsyncedCount = offlineDBGetUnsyncedCount();
    storageSetSyncPending(unsyncedCount);
    
    // Ustaw odpowiedź dla ekranu wyniku
    g_ctx.apiResponse.success = true;
    g_ctx.apiResponse.name = user.name;
    g_ctx.apiResponse.message = (eventType == "WEJSCIE") ? "Witamy" : "Do widzenia";
    g_ctx.apiResponse.type = eventType;
    
    g_ctx.changeState(STATE_RESULT_SUCCESS);
}

void handleOnlineAuthentication() {
    // Istniejący kod dla trybu online
    // ... (bez zmian)
}
```

**Estymacja czasu:** 10-12 godzin  
**Priorytet:** Wysoki  
**Zależności:** Krok 2 (SQLite), Krok 3 (NVS), Krok 4 (Mode Selection)

---

### Krok 6: Task Synchronizacji w Tle

**Pliki do modyfikacji:**
- `src/main.cpp` (nowy task FreeRTOS)

**Działania:**

1. **Dodaj globalną zmienną dla task:**
```cpp
TaskHandle_t g_syncTaskHandle = nullptr;
bool g_syncInProgress = false;
```

2. **Implementacja task synchronizacji:**
```cpp
void syncWorkerTask(void* param) {
    DEBUG_PRINTLN("Sync worker task started");
    
    for (;;) {
        // Czekaj 30 sekund między próbami synchronizacji
        vTaskDelay(pdMS_TO_TICKS(30000));
        
        // Sprawdź warunki synchronizacji
        bool offlineMode = storageGetOfflineMode();
        bool wifiConnected = wifiIsConnected();
        int unsyncedCount = offlineDBGetUnsyncedCount();
        
        if (!offlineMode || !wifiConnected || unsyncedCount == 0) {
            continue;  // Nie ma co synchronizować
        }
        
        DEBUG_PRINTF("Starting sync: %d events pending\n", unsyncedCount);
        g_syncInProgress = true;
        
        // Pobierz niezsynchronizowane zdarzenia (max 10 na raz)
        EventRecord events[10];
        int count = 0;
        if (!offlineDBGetUnsyncedEvents(events, 10, count)) {
            DEBUG_PRINTLN("ERROR: Failed to fetch unsynced events");
            g_syncInProgress = false;
            continue;
        }
        
        // Synchronizuj każde zdarzenie
        int successCount = 0;
        for (int i = 0; i < count; i++) {
            EventRecord& evt = events[i];
            
            // 1. Upload zdjęcia na FTP (jeśli istnieje)
            String ftpFilename = "";
            if (evt.photo_path.length() > 0) {
                File photoFile = SD_MMC.open(evt.photo_path.c_str(), FILE_READ);
                if (photoFile) {
                    size_t fileSize = photoFile.size();
                    uint8_t* photoBuffer = (uint8_t*)malloc(fileSize);
                    if (photoBuffer) {
                        photoFile.read(photoBuffer, fileSize);
                        photoFile.close();
                        
                        // Upload do FTP
                        String timestamp = String(evt.timestamp);
                        ftpFilename = "RCP_" + timestamp + "_" + String(evt.id_pracownika) + ".jpg";
                        
                        if (ftpUploadPhoto(photoBuffer, fileSize, ftpFilename)) {
                            DEBUG_PRINTF("Photo uploaded: %s\n", ftpFilename.c_str());
                        } else {
                            DEBUG_PRINTLN("ERROR: FTP upload failed");
                            ftpFilename = "";  // Wyślij bez zdjęcia
                        }
                        
                        free(photoBuffer);
                    } else {
                        photoFile.close();
                    }
                }
            }
            
            // 2. Wyślij zdarzenie do API
            AuthData authData;
            authData.method = (evt.auth_method == "RFID") ? AUTH_RFID : AUTH_PIN;
            authData.uid = (authData.method == AUTH_RFID) ? evt.auth_identifier : "";
            authData.pin = (authData.method == AUTH_PIN) ? evt.auth_identifier : "";
            authData.filename = ftpFilename;
            authData.timestamp = evt.timestamp;
            
            APIResponse response;
            if (apiSendAuth(authData, response)) {
                // Sukces - oznacz jako zsynchronizowane
                offlineDBMarkEventSynced(evt.id);
                successCount++;
                DEBUG_PRINTF("Event %d synced successfully\n", evt.id);
            } else {
                DEBUG_PRINTF("ERROR: Failed to sync event %d\n", evt.id);
            }
            
            // Pauza między requestami (500ms)
            vTaskDelay(pdMS_TO_TICKS(500));
        }
        
        // Aktualizuj statystyki
        int remainingUnsynced = offlineDBGetUnsyncedCount();
        storageSetSyncPending(remainingUnsynced);
        storageSetLastSyncTime(millis() / 1000);
        
        DEBUG_PRINTF("Sync completed: %d/%d events synced, %d remaining\n", 
                     successCount, count, remainingUnsynced);
        
        g_syncInProgress = false;
    }
}
```

3. **Uruchomienie task w `setup()`:**
```cpp
void setup() {
    // ... istniejący kod inicjalizacji ...
    
    // Uruchom task synchronizacji jeśli tryb offline
    if (storageGetOfflineMode()) {
        xTaskCreatePinnedToCore(
            syncWorkerTask,
            "syncWorker",
            12288,              // Stack size (12KB)
            nullptr,
            2,                  // Priority (wyższy niż background worker)
            &g_syncTaskHandle,
            1                   // Core 1
        );
        DEBUG_PRINTLN("Sync worker task created");
    }
}
```

4. **Wizualizacja synchronizacji w `handleStateIdle()`:**
```cpp
void handleStateIdle() {
    if (g_ctx.needsRedraw) {
        // ... istniejący kod rysowania IDLE ...
        
        // Dodaj status synchronizacji w trybie offline
        if (storageGetOfflineMode()) {
            int unsyncedCount = storageGetSyncPending();
            
            if (unsyncedCount > 0) {
                String syncStatus = "Niezsync: " + String(unsyncedCount);
                uint16_t color = g_syncInProgress ? COLOR_WARNING : COLOR_TEXT_DIM;
                displayDrawText(10, 220, syncStatus, color, 1);
                
                if (g_syncInProgress) {
                    displayDrawText(200, 220, "Sync...", COLOR_WARNING, 1);
                }
            }
        }
        
        g_ctx.needsRedraw = false;
    }
    
    // ... reszta kodu IDLE ...
}
```

**Estymacja czasu:** 8-10 godzin  
**Priorytet:** Średni  
**Zależności:** Krok 5 (Autentykacja)

---

## 4. Zarządzanie Danymi Użytkowników

### Opcja A: Import z Pliku CSV na Karcie SD

**Format pliku `/sdcard/rcp/config/users.csv`:**
```csv
id_pracownika,name,rfid_tag_1,rfid_tag_2,rfid_tag_3,pin
12,Jan Kowalski,04 78 59 60 B8 2A 81,04 B0 A1 6F BA 2A 81,,88080703299
15,Anna Nowak,04 AB CD EF 12 34 56,,,12345678901
20,Piotr Nowicki,,,,98765432109
```

**Funkcja importu w `offline_db.cpp`:**
```cpp
bool offlineDBImportUsersFromCSV(const String& csvPath) {
    File file = SD_MMC.open(csvPath.c_str(), FILE_READ);
    if (!file) {
        DEBUG_PRINTLN("ERROR: Cannot open CSV file");
        return false;
    }
    
    int imported = 0;
    String line;
    bool firstLine = true;  // Pomiń nagłówek
    
    while (file.available()) {
        line = file.readStringUntil('\n');
        line.trim();
        
        if (firstLine) {
            firstLine = false;
            continue;
        }
        
        if (line.length() == 0) continue;
        
        // Parsuj CSV
        int idx = 0;
        String fields[6];
        int start = 0;
        for (int i = 0; i <= line.length(); i++) {
            if (i == line.length() || line[i] == ',') {
                fields[idx++] = line.substring(start, i);
                start = i + 1;
                if (idx >= 6) break;
            }
        }
        
        // Utwórz rekord użytkownika
        UserRecord user;
        user.id_pracownika = fields[0].toInt();
        user.name = fields[1];
        user.rfid_tag_1 = fields[2];
        user.rfid_tag_2 = fields[3];
        user.rfid_tag_3 = fields[4];
        user.pin = fields[5];
        user.is_active = true;
        
        if (offlineDBAddUser(user)) {
            imported++;
        }
    }
    
    file.close();
    DEBUG_PRINTF("Imported %d users from CSV\n", imported);
    return true;
}
```

**Wywołanie w `handleStateOfflineInit()`:**
```cpp
// Sprawdź czy istnieje plik CSV
if (SD_MMC.exists("/rcp/config/users.csv")) {
    displayDrawText(60, 200, "Importuje uzytkownikow...", COLOR_WARNING, 1);
    offlineDBImportUsersFromCSV("/rcp/config/users.csv");
    
    // Opcjonalnie: usuń plik po imporcie
    // SD_MMC.remove("/rcp/config/users.csv");
}
```

### Opcja B: Pobieranie z API i Zapis Lokalnie

**Nowa funkcja API w `network/api.cpp`:**
```cpp
bool apiFetchAllUsers(UserRecord* outUsers, int maxCount, int& outCount) {
    HTTPClient http;
    http.begin("http://www.promirbud.eu/faktury/api_users.php");
    http.setTimeout(10000);
    
    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        DEBUG_PRINTF("ERROR: HTTP GET failed, code: %d\n", httpCode);
        http.end();
        return false;
    }
    
    String payload = http.getString();
    http.end();
    
    // Parsuj JSON
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);
    if (error) {
        DEBUG_PRINTLN("ERROR: JSON parse failed");
        return false;
    }
    
    JsonArray users = doc["users"];
    outCount = min((int)users.size(), maxCount);
    
    for (int i = 0; i < outCount; i++) {
        JsonObject u = users[i];
        outUsers[i].id_pracownika = u["id_pracownika"];
        outUsers[i].name = u["name"].as<String>();
        outUsers[i].rfid_tag_1 = u["rfid_tag_1"].as<String>();
        outUsers[i].rfid_tag_2 = u["rfid_tag_2"].as<String>();
        outUsers[i].rfid_tag_3 = u["rfid_tag_3"].as<String>();
        outUsers[i].pin = u["pin"].as<String>();
        outUsers[i].is_active = u["is_active"];
    }
    
    return true;
}
```

**Tryb konfiguracyjny - pobieranie użytkowników:**
```cpp
void handleStateOfflineConfig() {
    // Ekran: "Pobieranie użytkowników z serwera..."
    
    if (!wifiIsConnected()) {
        // Połącz WiFi tymczasowo
        g_ctx.changeState(STATE_WIFI_CONNECTING);
        return;
    }
    
    UserRecord users[100];
    int count = 0;
    
    if (apiFetchAllUsers(users, 100, count)) {
        // Wyczyść starą bazę
        offlineDBClearUsers();
        
        // Dodaj nowych użytkowników
        for (int i = 0; i < count; i++) {
            offlineDBAddUser(users[i]);
        }
        
        displayDrawText(60, 180, "Pobrano: " + String(count) + " uzytkownikow", COLOR_SUCCESS, 1);
        delay(2000);
    } else {
        displayDrawText(60, 180, "BLAD: Nie udalo sie pobrać", COLOR_ERROR, 1);
        delay(3000);
    }
    
    g_ctx.changeState(STATE_IDLE);
}
```

---

## 5. Harmonogram Implementacji

| Krok | Zadanie | Czas (h) | Tydzień | Status |
|------|---------|----------|---------|--------|
| 1 | Konfiguracja SD Card | 4-6 | 1 | ⬜ |
| 2 | Moduł SQLite | 8-12 | 1-2 | ⬜ |
| 3 | Rozszerzenie NVS | 2-3 | 2 | ⬜ |
| 4 | Ekran wyboru trybu | 4-6 | 2 | ⬜ |
| 5 | Autentykacja offline | 10-12 | 3 | ⬜ |
| 6 | Task synchronizacji | 8-10 | 3-4 | ⬜ |
| 7 | Import użytkowników (CSV) | 4-6 | 4 | ⬜ |
| 8 | Testy końcowe | 8-10 | 4-5 | ⬜ |

**Łączny czas:** ~48-65 godzin  
**Okres realizacji:** 4-5 tygodni (przy 10-15h/tydzień)

---

## 6. Diagram Przepływu Danych

```
┌────────────────────────────────────────────────────────────────┐
│                         BOOT                                   │
│  • Sprawdź NVS: offline_mode                                   │
│  • Jeśli brak ustawień → Ekran wyboru trybu                    │
└────────────────┬───────────────────────────────────────────────┘
                 │
        ┌────────┴────────┐
        │                 │
    ONLINE            OFFLINE
        │                 │
        ▼                 ▼
┌─────────────────┐  ┌──────────────────┐
│ WiFi Connection │  │ SD Card Init     │
│ API Available   │  │ SQLite Open      │
└────────┬────────┘  └────────┬─────────┘
         │                    │
         ▼                    ▼
┌─────────────────┐  ┌──────────────────────────┐
│  IDLE (Online)  │  │   IDLE (Offline)         │
│  • RFID Scan    │  │   • RFID Scan            │
│  • Camera       │  │   • Query Local DB       │
│  • API Request  │  │   • Log to SQLite        │
│  • FTP Upload   │  │   • Save Photo to SD     │
└─────────────────┘  └────────┬─────────────────┘
                              │
                              │ WiFi Available?
                              ▼
                     ┌──────────────────────────┐
                     │  Background Sync Task    │
                     │  (FreeRTOS Task, Core 1) │
                     │  • Check WiFi status     │
                     │  • Fetch unsynced events │
                     │  • Upload photos (FTP)   │
                     │  • Send events (API)     │
                     │  • Mark as synced        │
                     └──────────────────────────┘
```

---

## 7. Zarządzanie Ryzykiem

### Ryzyka Techniczne

| Ryzyko | Prawdopodobieństwo | Wpływ | Mitygacja |
|--------|-------------------|-------|-----------|
| Brak karty SD | Średnie | Wysoki | Komunikat błędu, przełączenie na tryb online |
| Przepełnienie karty SD | Niskie | Średni | Rotacja starych zdjęć, limity (max 1000 zdarzeń) |
| Błąd SQLite (korupcja DB) | Niskie | Wysoki | Backup DB co 24h, odtwarzanie z backup |
| Konflikt synchronizacji | Średnie | Średni | Kolejka synchronizacji, retry mechanism |
| Zużycie karty SD | Niskie | Średni | Tryb WAL, batch writes, wear leveling |

### Ryzyka Użytkowe

| Ryzyko | Prawdopodobieństwo | Wpływ | Mitygacja |
|--------|-------------------|-------|-----------|
| Użytkownik nie wie jak dodać użytkowników | Wysokie | Wysoki | Instrukcja obsługi, przykładowy CSV |
| Zapomnienie o synchronizacji | Średnie | Średni | Automatyczna synchronizacja w tle |
| Duplikacja danych | Niskie | Średni | ID zdarzenia jako klucz unikalny w API |

---

## 8. Testy i Walidacja

### Scenariusze Testowe

1. **Test podstawowy - offline:**
   - Włóż kartę SD
   - Wybierz tryb offline
   - Dodaj użytkowników (CSV)
   - Zeskanuj kartę RFID
   - Sprawdź zapis zdarzenia w bazie
   - Sprawdź zdjęcie na SD

2. **Test synchronizacji:**
   - Pracuj w trybie offline (10 zdarzeń)
   - Połącz WiFi
   - Sprawdź automatyczną synchronizację
   - Zweryfikuj dane na serwerze

3. **Test awarii:**
   - Usuń kartę SD w trakcie pracy
   - Sprawdź komunikat błędu
   - Włóż kartę ponownie
   - Sprawdź odtworzenie połączenia

4. **Test wydajności:**
   - 1000 użytkowników w bazie
   - Zmierz czas autentykacji (<500ms)
   - Zmierz czas synchronizacji (100 zdarzeń)

---

## 9. Dokumentacja dla Użytkownika

### Przygotowanie Karty SD

1. Sformatuj kartę SD na FAT32 (Windows: Eksplorator → Format)
2. Utwórz strukturę katalogów:
   ```
   rcp/
   ├── config/
   └── photos/
   ```
3. Opcjonalnie: dodaj plik `users.csv` w katalogu `config/`

### Format Pliku users.csv

```csv
id_pracownika,name,rfid_tag_1,rfid_tag_2,rfid_tag_3,pin
12,Jan Kowalski,04 78 59 60 B8 2A 81,,,88080703299
15,Anna Nowak,04 AB CD EF 12 34 56,,,12345678901
```

- **id_pracownika** - unikalny numer pracownika (liczba całkowita)
- **name** - imię i nazwisko (tekst)
- **rfid_tag_1/2/3** - UID karty RFID (format: XX XX XX XX XX XX XX, WIELKIE LITERY)
- **pin** - kod PIN (11 cyfr)

### Przełączanie Trybów

1. **Pierwszy start:** System wyświetli ekran wyboru trybu
2. **Zmiana trybu:** Przytrzymaj ekran (5s) w menu wyboru
3. **Tryb online → offline:** Dane z serwera nie będą automatycznie pobrane
4. **Tryb offline → online:** Niezsynchronizowane zdarzenia zostaną automatycznie wysłane

---

## 10. Podsumowanie

### Korzyści Implementacji

✅ **Autonomiczność** - Urządzenie działa bez WiFi  
✅ **Niezawodność** - Brak utraty danych przy awarii sieci  
✅ **Szybkość** - Lokalna autentykacja (~200ms vs ~3000ms online)  
✅ **Backup** - Wszystkie dane bezpiecznie na SD card  
✅ **Elastyczność** - Łatwe przełączanie online ↔ offline  

### Kluczowe Metryki

- **Pojemność:** 1000 użytkowników, 10,000 zdarzeń (~30 MB)
- **Wydajność:** Autentykacja <500ms, synchronizacja ~2s/zdarzenie
- **Pamięć:** +150 KB flash, +140 KB SRAM
- **Czas implementacji:** 4-5 tygodni (48-65h)

### Następne Kroki

1. ✅ Zatwierdzenie planu przez użytkownika
2. ⬜ Zamówienie komponentów (karta SD + adapter, jeśli brak)
3. ⬜ Implementacja Step 1-2 (SD + SQLite)
4. ⬜ Testy wstępne
5. ⬜ Implementacja Step 3-6 (UI + logika)
6. ⬜ Testy końcowe i deployment

---

**Dokument przygotował:** GitHub Copilot  
**Data:** 27 grudnia 2025  
**Wersja:** 1.0
