#ifndef OFFLINE_DB_H
#define OFFLINE_DB_H

#include <Arduino.h>
#include <sqlite3.h>

// ===============================================
// DATA STRUCTURES
// ===============================================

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

// ===============================================
// DATABASE INITIALIZATION
// ===============================================

/**
 * Initialize SQLite database on SD card
 * @return true if successful, false otherwise
 */
bool offlineDBInit();

/**
 * Close database connection
 */
void offlineDBClose();

/**
 * Check if database is open
 * @return true if database is open
 */
bool offlineDBIsOpen();

/**
 * Create database tables if they don't exist
 * @return true if successful
 */
bool offlineDBCreateTables();

// ===============================================
// USER OPERATIONS
// ===============================================

/**
 * Add a user to the database
 * @param user User record to add
 * @return true if successful
 */
bool offlineDBAddUser(const UserRecord& user);

/**
 * Find user by RFID tag (checks all 3 tags)
 * @param uid RFID UID to search for
 * @param outUser Output user record if found
 * @return true if user found
 */
bool offlineDBFindUserByRFID(const String& uid, UserRecord& outUser);

/**
 * Find user by PIN code
 * @param pin PIN to search for
 * @param outUser Output user record if found
 * @return true if user found
 */
bool offlineDBFindUserByPIN(const String& pin, UserRecord& outUser);

/**
 * Get total number of users in database
 * @return User count
 */
int offlineDBGetUserCount();

/**
 * Clear all users from database
 * @return true if successful
 */
bool offlineDBClearUsers();

// ===============================================
// EVENT OPERATIONS
// ===============================================

/**
 * Log an event to the database
 * @param event Event record to log
 * @return true if successful
 */
bool offlineDBLogEvent(const EventRecord& event);

/**
 * Get count of unsynced events
 * @return Number of unsynced events
 */
int offlineDBGetUnsyncedCount();

/**
 * Get unsynced events from database
 * @param outEvents Output array to store events
 * @param maxCount Maximum number of events to retrieve
 * @param outCount Actual number of events retrieved
 * @return true if successful
 */
bool offlineDBGetUnsyncedEvents(EventRecord* outEvents, int maxCount, int& outCount);

/**
 * Mark an event as synced
 * @param eventId Event ID to mark
 * @return true if successful
 */
bool offlineDBMarkEventSynced(int eventId);

/**
 * Get last event for a specific user
 * @param id_pracownika User ID to search for
 * @param outEvent Output event record if found
 * @return true if event found
 */
bool offlineDBGetLastUserEvent(int id_pracownika, EventRecord& outEvent);

// ===============================================
// UTILITY FUNCTIONS
// ===============================================

/**
 * Import users from CSV file
 * @param csvPath Path to CSV file
 * @return true if successful
 */
bool offlineDBImportUsersFromCSV(const String& csvPath);

/**
 * Get last error message
 * @return Error message string
 */
String offlineDBGetLastError();

/**
 * Print database statistics to serial
 */
void offlineDBPrintStats();

#endif // OFFLINE_DB_H
