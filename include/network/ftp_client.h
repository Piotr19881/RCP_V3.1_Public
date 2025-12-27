#ifndef FTP_CLIENT_H
#define FTP_CLIENT_H

#include <Arduino.h>

// Initialize FTP client
void ftpInit();

// Upload photo to FTP server
// Returns true if successful, false otherwise
bool ftpUploadPhoto(uint8_t* buffer, size_t size, const char* filename);

// Get last error message
String ftpGetLastError();

#endif // FTP_CLIENT_H
