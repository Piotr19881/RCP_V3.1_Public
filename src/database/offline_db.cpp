#include "database/offline_db.h"
#include "config.h"
#include <SD_MMC.h>

#define DB_PATH "/sdcard/rcp_offline.db"

static sqlite3 *db = nullptr;
static String lastError = "";

// ===============================================
// DATABASE INITIALIZATION
// ===============================================

bool offlineDBInit() {
    DEBUG_PRINTLN("[DB] Initializing SQLite database...");
    
    int rc = sqlite3_open(DB_PATH, &db);
    if (rc != SQLITE_OK) {
        lastError = String("Cannot open database: ") + sqlite3_errmsg(db);
        DEBUG_PRINTLN(lastError);
        sqlite3_close(db);
        db = nullptr;
        return false;
    }
    
    // Performance optimization
    sqlite3_exec(db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "PRAGMA cache_size=-2000;", nullptr, nullptr, nullptr);  // 2MB cache
    sqlite3_exec(db, "PRAGMA synchronous=NORMAL;", nullptr, nullptr, nullptr);
    
    DEBUG_PRINTLN("[DB] SQLite database opened successfully");
    
    // Create tables
    if (!offlineDBCreateTables()) {
        return false;
    }
    
    return true;
}

bool offlineDBCreateTables() {
    char *errMsg = nullptr;
    
    // Users table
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
    
    // Events table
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
    
    DEBUG_PRINTLN("[DB] Database tables created successfully");
    return true;
}

void offlineDBClose() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
        DEBUG_PRINTLN("[DB] SQLite database closed");
    }
}

bool offlineDBIsOpen() {
    return db != nullptr;
}

// ===============================================
// USER OPERATIONS
// ===============================================

bool offlineDBAddUser(const UserRecord& user) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "INSERT OR REPLACE INTO users (id_pracownika, name, rfid_tag_1, rfid_tag_2, rfid_tag_3, pin, is_active) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?);";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_int(stmt, 1, user.id_pracownika);
    sqlite3_bind_text(stmt, 2, user.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, user.rfid_tag_1.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, user.rfid_tag_2.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, user.rfid_tag_3.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, user.pin.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 7, user.is_active ? 1 : 0);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        lastError = String("Insert failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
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

bool offlineDBFindUserByPIN(const String& pin, UserRecord& outUser) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "SELECT id_pracownika, name, rfid_tag_1, rfid_tag_2, rfid_tag_3, pin, is_active "
                      "FROM users WHERE pin=? AND is_active=1;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, pin.c_str(), -1, SQLITE_TRANSIENT);
    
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

int offlineDBGetUserCount() {
    if (!db) return 0;
    
    sqlite3_stmt *stmt;
    const char *sql = "SELECT COUNT(*) FROM users WHERE is_active=1;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) return 0;
    
    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    
    sqlite3_finalize(stmt);
    return count;
}

bool offlineDBClearUsers() {
    if (!db) return false;
    
    char *errMsg = nullptr;
    int rc = sqlite3_exec(db, "DELETE FROM users;", nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        lastError = String("Delete failed: ") + errMsg;
        sqlite3_free(errMsg);
        return false;
    }
    
    return true;
}

// ===============================================
// EVENT OPERATIONS
// ===============================================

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

bool offlineDBGetUnsyncedEvents(EventRecord* outEvents, int maxCount, int& outCount) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "SELECT id, id_pracownika, timestamp, event_type, auth_method, auth_identifier, photo_path "
                      "FROM events WHERE is_synced=0 ORDER BY timestamp ASC LIMIT ?;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_int(stmt, 1, maxCount);
    
    outCount = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && outCount < maxCount) {
        outEvents[outCount].id = sqlite3_column_int(stmt, 0);
        outEvents[outCount].id_pracownika = sqlite3_column_int(stmt, 1);
        outEvents[outCount].timestamp = sqlite3_column_int64(stmt, 2);
        outEvents[outCount].event_type = String((const char*)sqlite3_column_text(stmt, 3));
        outEvents[outCount].auth_method = String((const char*)sqlite3_column_text(stmt, 4));
        outEvents[outCount].auth_identifier = String((const char*)sqlite3_column_text(stmt, 5));
        outEvents[outCount].photo_path = sqlite3_column_text(stmt, 6) ? 
            String((const char*)sqlite3_column_text(stmt, 6)) : "";
        outEvents[outCount].is_synced = false;
        outCount++;
    }
    
    sqlite3_finalize(stmt);
    return true;
}

bool offlineDBMarkEventSynced(int eventId) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "UPDATE events SET is_synced=1, sync_timestamp=strftime('%s', 'now') WHERE id=?;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_int(stmt, 1, eventId);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        lastError = String("Update failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    return true;
}

bool offlineDBGetLastUserEvent(int id_pracownika, EventRecord& outEvent) {
    if (!db) return false;
    
    sqlite3_stmt *stmt;
    const char *sql = "SELECT id, timestamp, event_type, auth_method, auth_identifier, photo_path, is_synced "
                      "FROM events WHERE id_pracownika=? ORDER BY timestamp DESC LIMIT 1;";
    
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        lastError = String("Prepare failed: ") + sqlite3_errmsg(db);
        return false;
    }
    
    sqlite3_bind_int(stmt, 1, id_pracownika);
    
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        outEvent.id = sqlite3_column_int(stmt, 0);
        outEvent.id_pracownika = id_pracownika;
        outEvent.timestamp = sqlite3_column_int64(stmt, 1);
        outEvent.event_type = String((const char*)sqlite3_column_text(stmt, 2));
        outEvent.auth_method = String((const char*)sqlite3_column_text(stmt, 3));
        outEvent.auth_identifier = String((const char*)sqlite3_column_text(stmt, 4));
        outEvent.photo_path = sqlite3_column_text(stmt, 5) ? 
            String((const char*)sqlite3_column_text(stmt, 5)) : "";
        outEvent.is_synced = sqlite3_column_int(stmt, 6) == 1;
        found = true;
    }
    
    sqlite3_finalize(stmt);
    return found;
}

// ===============================================
// UTILITY FUNCTIONS
// ===============================================

bool offlineDBImportUsersFromCSV(const String& csvPath) {
    File file = SD_MMC.open(csvPath.c_str(), FILE_READ);
    if (!file) {
        lastError = "Cannot open CSV file: " + csvPath;
        DEBUG_PRINTLN(lastError);
        return false;
    }
    
    int imported = 0;
    String line;
    bool firstLine = true;  // Skip header
    
    while (file.available()) {
        line = file.readStringUntil('\n');
        line.trim();
        
        if (firstLine) {
            firstLine = false;
            continue;
        }
        
        if (line.length() == 0) continue;
        
        // Parse CSV (simple comma split)
        int idx = 0;
        String fields[7];
        int start = 0;
        for (int i = 0; i <= line.length(); i++) {
            if (i == line.length() || line[i] == ',') {
                fields[idx++] = line.substring(start, i);
                fields[idx - 1].trim();
                start = i + 1;
                if (idx >= 7) break;
            }
        }
        
        if (idx < 2) continue;  // Need at least id and name
        
        // Create user record
        UserRecord user;
        user.id_pracownika = fields[0].toInt();
        user.name = fields[1];
        user.rfid_tag_1 = (idx > 2) ? fields[2] : "";
        user.rfid_tag_2 = (idx > 3) ? fields[3] : "";
        user.rfid_tag_3 = (idx > 4) ? fields[4] : "";
        user.pin = (idx > 5) ? fields[5] : "";
        user.is_active = true;
        
        if (offlineDBAddUser(user)) {
            imported++;
        }
    }
    
    file.close();
    DEBUG_PRINTF("[DB] Imported %d users from CSV\n", imported);
    return true;
}

String offlineDBGetLastError() {
    return lastError;
}

void offlineDBPrintStats() {
    if (!db) {
        DEBUG_PRINTLN("[DB] Database not open");
        return;
    }
    
    int userCount = offlineDBGetUserCount();
    int unsyncedCount = offlineDBGetUnsyncedCount();
    
    DEBUG_PRINTLN("\n[DB] ===== DATABASE STATISTICS =====");
    DEBUG_PRINTF("[DB] Active users: %d\n", userCount);
    DEBUG_PRINTF("[DB] Unsynced events: %d\n", unsyncedCount);
    DEBUG_PRINTLN("[DB] ==================================\n");
}
