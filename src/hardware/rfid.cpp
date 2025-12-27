#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include "config.h"

// ===============================================
// RFID INSTANCE
// ===============================================

MFRC522 mfrc522(RF_SDA, RF_RST);

// ===============================================
// RFID STATE
// ===============================================

struct RFIDState {
    bool cardPresent;
    String uid;
    unsigned long lastReadTime;
};

RFIDState rfidState = {false, "", 0};

// ===============================================
// INITIALIZATION
// ===============================================

bool rfidInit() {
    DEBUG_PRINTLN("[RFID] Initializing RC522...");
    
    // Initialize RFID reader
    mfrc522.PCD_Init();
    
    // Check version register
    byte version = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);
    
    DEBUG_PRINTF("[RFID] Firmware version: 0x%02X\n", version);
    
    if (version == 0x00 || version == 0xFF) {
        DEBUG_PRINTLN("[RFID] ERROR: RC522 not found or communication error!");
        return false;
    }
    
    DEBUG_PRINTLN("[RFID] RC522 initialized successfully");
    return true;
}

// ===============================================
// CARD DETECTION
// ===============================================

bool rfidPoll() {
    // Don't poll too frequently
    unsigned long now = millis();
    if (now - rfidState.lastReadTime < RFID_POLL_INTERVAL_MS) {
        return false;
    }
    rfidState.lastReadTime = now;
    
    // Check for new card
    if (!mfrc522.PICC_IsNewCardPresent()) {
        rfidState.cardPresent = false;
        return false;
    }
    
    // Read card serial
    if (!mfrc522.PICC_ReadCardSerial()) {
        rfidState.cardPresent = false;
        return false;
    }
    
    // Card detected!
    rfidState.cardPresent = true;
    
    // Read UID
    rfidState.uid = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
        if (mfrc522.uid.uidByte[i] < 0x10) {
            rfidState.uid += "0";
        }
        rfidState.uid += String(mfrc522.uid.uidByte[i], HEX);
        
        if (i < mfrc522.uid.size - 1) {
            rfidState.uid += " ";
        }
    }
    rfidState.uid.toUpperCase();
    
    DEBUG_PRINTF("[RFID] Card detected: %s\n", rfidState.uid.c_str());
    
    // Halt card to prepare for next read
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    
    return true;
}

// ===============================================
// GETTERS
// ===============================================

bool rfidIsCardPresent() {
    return rfidState.cardPresent;
}

String rfidGetUID() {
    return rfidState.uid;
}

void rfidClearUID() {
    rfidState.uid = "";
    rfidState.cardPresent = false;
}

// ===============================================
// DIAGNOSTICS
// ===============================================

void rfidPrintDiagnostics() {
    DEBUG_PRINTLN("[RFID] === Diagnostics ===");
    DEBUG_PRINTF("[RFID] Version: 0x%02X\n", 
                 mfrc522.PCD_ReadRegister(mfrc522.VersionReg));
    
    // Read other important registers
    DEBUG_PRINTF("[RFID] ComIrq: 0x%02X\n", 
                 mfrc522.PCD_ReadRegister(mfrc522.ComIrqReg));
    DEBUG_PRINTF("[RFID] Status: 0x%02X\n", 
                 mfrc522.PCD_ReadRegister(mfrc522.Status2Reg));
    DEBUG_PRINTF("[RFID] Error: 0x%02X\n", 
                 mfrc522.PCD_ReadRegister(mfrc522.ErrorReg));
}

// ===============================================
// ADVANCED
// ===============================================

bool rfidTestCommunication() {
    byte version = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);
    return (version != 0x00 && version != 0xFF);
}

void rfidSelfTest() {
    DEBUG_PRINTLN("[RFID] Running self-test...");
    bool result = mfrc522.PCD_PerformSelfTest();
    
    if (result) {
        DEBUG_PRINTLN("[RFID] Self-test PASSED");
    } else {
        DEBUG_PRINTLN("[RFID] Self-test FAILED");
    }
    
    // Re-initialize after self-test
    mfrc522.PCD_Init();
}
