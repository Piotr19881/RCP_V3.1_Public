#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <Arduino.h>
#include "states.h"

// Initialize/reset API client state
void apiInit();

// Send authentication + photo metadata to backend API
// Fills APIResponse; returns true on successful HTTP + parsed payload
bool apiSendAuth(const AuthData& auth, APIResponse& outResponse);

// Retrieve last error (HTTP/JSON/connection)
String apiGetLastError();

#endif // API_CLIENT_H
