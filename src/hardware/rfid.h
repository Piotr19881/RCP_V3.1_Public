#ifndef RFID_H
#define RFID_H

#include <Arduino.h>

// Initialization
bool rfidInit();

// Card detection
bool rfidPoll();
bool rfidIsCardPresent();

// Data access
String rfidGetUID();
void rfidClearUID();

// Diagnostics
void rfidPrintDiagnostics();
bool rfidTestCommunication();
void rfidSelfTest();

#endif // RFID_H
