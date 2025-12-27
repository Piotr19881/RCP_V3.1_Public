#include "network/api_client.h"
#include "../../include/config.h"
#include <WiFi.h>
#include <ArduinoHttpClient.h>
#include <ArduinoJson.h>

static String s_lastError = "";

void apiInit() {
    s_lastError = "";
}

static void setError(const String& msg) {
    s_lastError = msg;
    DEBUG_PRINTLN("[API] " + msg);
}

String apiGetLastError() {
    return s_lastError;
}

bool apiSendAuth(const AuthData& auth, APIResponse& outResponse) {
    outResponse.reset();
    s_lastError = "";

    if (!WiFi.isConnected()) {
        setError("WiFi not connected");
        return false;
    }

    // Build JSON payload
    StaticJsonDocument<256> doc;
    // Keep spaces in UID because DB stores tags with spaces ("04 78 59 60 B8 2A 81")
    String uidClean = auth.uid;
    uidClean.trim();
    String pinClean = auth.pin;
    pinClean.trim();

    doc["uid"] = (auth.method == AUTH_RFID) ? uidClean : "";
    doc["pin"] = (auth.method == AUTH_PIN) ? pinClean : "";
    doc["filename"] = auth.filename; // may be empty if upload failed

    String payload;
    serializeJson(doc, payload);

    DEBUG_PRINTLN("[API] Sending request to /faktury/api.php");
    DEBUG_PRINTF("[API] Payload: %s\n", payload.c_str());

    WiFiClient wifiClient;
    wifiClient.setTimeout((API_TIMEOUT_MS / 1000) + 1); // seconds
    HttpClient client(wifiClient, "www.promirbud.eu", 80);

    client.beginRequest();
    client.post("/faktury/api.php");
    client.sendHeader("Content-Type", "application/json");
    client.sendHeader("Connection", "close");
    client.sendHeader("Content-Length", payload.length());
    client.beginBody();
    client.print(payload);
    client.endRequest();

    int statusCode = client.responseStatusCode();
    String responseBody = client.responseBody();

    if (statusCode <= 0) {
        setError("HTTP error: " + String(statusCode));
        return false;
    }

    DEBUG_PRINTF("[API] HTTP %d\n", statusCode);
    DEBUG_PRINTLN("[API] Body: " + responseBody);

    // Parse JSON response
    StaticJsonDocument<384> resp;
    DeserializationError err = deserializeJson(resp, responseBody);
    if (err) {
        setError(String("JSON parse error: ") + err.c_str());
        return false;
    }

    const char* status = resp["status"] | "";
    outResponse.name = resp["name"] | "";
    outResponse.message = resp["message"] | "";
    outResponse.type = resp["type"] | "";
    outResponse.code = statusCode;

    if (strcmp(status, "success") == 0) {
        outResponse.success = true;
    } else if (strcmp(status, "denied") == 0) {
        outResponse.success = false;
    } else {
        // Treat any other status as error
        outResponse.success = false;
        if (outResponse.message.isEmpty()) {
            outResponse.message = "Nieznany status API";
        }
    }

    return true;
}
