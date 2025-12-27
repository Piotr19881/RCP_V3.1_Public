#include "network/ftp_client.h"
#include "../../include/config.h"
#include <WiFi.h>
#include <WiFiClient.h>

static String s_lastError = "";
static const int FTP_CONNECT_TIMEOUT_MS = 10000; // Control connection timeout
static const int FTP_DATA_CONNECT_TIMEOUT_MS = 10000; // Data connection timeout
static const int FTP_MAX_RETRIES = 3;

void ftpInit() {
    s_lastError = "";
}

// Helper function to read FTP response (returns last line, consumes all pending lines)
String readFTPResponse(WiFiClient& client, int timeout = 5000) {
    String line = "";
    String lastLine = "";
    unsigned long start = millis();

    while (millis() - start < (unsigned long)timeout) {
        while (client.available()) {
            char c = client.read();
            if (c == '\r') continue;
            if (c == '\n') {
                if (line.length() > 0) {
                    lastLine = line;
                    line = "";
                }
            } else {
                line += c;
            }
        }

        // If no data pending and we already have a line, break
        if (!client.available() && lastLine.length() > 0) {
            break;
        }

        delay(5);
    }

    // If nothing read, return partial line
    if (lastLine.length() == 0) {
        lastLine = line;
    }
    return lastLine;
}

// Helper function to get FTP response code
int getFTPCode(String response) {
    if (response.length() >= 3) {
        return response.substring(0, 3).toInt();
    }
    return 0;
}

bool ftpUploadPhoto(uint8_t* buffer, size_t size, const char* filename) {
    if (!WiFi.isConnected()) {
        s_lastError = "WiFi not connected";
        Serial.println("[FTP] " + s_lastError);
        return false;
    }
    
    if (buffer == NULL || size == 0) {
        s_lastError = "Invalid buffer";
        Serial.println("[FTP] " + s_lastError);
        return false;
    }
    
    Serial.printf("[FTP] Uploading %s (%d bytes) to %s\n", filename, size, FTP_HOST);
    
    WiFiClient client;
    WiFiClient dataClient;
    
    // Connect to FTP server with retries
    bool connected = false;
    for (int attempt = 1; attempt <= FTP_MAX_RETRIES; attempt++) {
        Serial.printf("[FTP] Connecting (try %d/%d)...\n", attempt, FTP_MAX_RETRIES);
        if (client.connect(FTP_HOST, FTP_PORT, FTP_CONNECT_TIMEOUT_MS)) {
            connected = true;
            break;
        }
        delay(200);
    }
    if (!connected) {
        s_lastError = "Connection failed";
        Serial.println("[FTP] " + s_lastError);
        return false;
    }
    
    // Read welcome message
    String response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    if (getFTPCode(response) != 220) {
        s_lastError = "FTP server not ready";
        client.stop();
        return false;
    }
    
    // Login - USER
    client.printf("USER %s\r\n", FTP_USER);
    response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    if (getFTPCode(response) != 331) {
        s_lastError = "USER command failed";
        client.stop();
        return false;
    }
    
    // Login - PASS
    client.printf("PASS %s\r\n", FTP_PASS);
    response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    if (getFTPCode(response) != 230) {
        s_lastError = "Authentication failed";
        client.stop();
        return false;
    }
    
    // Change to upload directory (create if missing)
    client.printf("CWD %s\r\n", FTP_PATH);
    response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    int cwdCode = getFTPCode(response);
    if (cwdCode != 250) {
        // Try to create directory then change into it
        client.printf("MKD %s\r\n", FTP_PATH);
        response = readFTPResponse(client);
        Serial.println("[FTP] " + response);
        client.printf("CWD %s\r\n", FTP_PATH);
        response = readFTPResponse(client);
        Serial.println("[FTP] " + response);
        cwdCode = getFTPCode(response);
        if (cwdCode != 250) {
            s_lastError = "CWD failed";
            client.stop();
            return false;
        }
    }
    
    // Set binary mode
    client.print("TYPE I\r\n");
    response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    if (getFTPCode(response) != 200) {
        s_lastError = "TYPE command failed";
        client.stop();
        return false;
    }
    
    // Enter passive mode
    client.print("PASV\r\n");
    response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    if (getFTPCode(response) != 227) {
        s_lastError = "PASV command failed";
        client.stop();
        return false;
    }
    
    // Parse PASV response to get data port
    // Format: 227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)
    int start = response.indexOf('(');
    int end = response.indexOf(')');
    if (start == -1 || end == -1) {
        s_lastError = "Failed to parse PASV response";
        client.stop();
        return false;
    }
    
    String pasvData = response.substring(start + 1, end);
    int commaPos[5];
    int idx = 0;
    for (int i = 0; i < pasvData.length() && idx < 5; i++) {
        if (pasvData[i] == ',') {
            commaPos[idx++] = i;
        }
    }
    
    if (idx != 5) {
        s_lastError = "Invalid PASV format";
        client.stop();
        return false;
    }
    
    String p1Str = pasvData.substring(commaPos[3] + 1, commaPos[4]);
    String p2Str = pasvData.substring(commaPos[4] + 1);
    int dataPort = p1Str.toInt() * 256 + p2Str.toInt();
    
    Serial.printf("[FTP] Data port: %d\n", dataPort);
    
    // Connect to data port with timeout
    if (!dataClient.connect(FTP_HOST, dataPort, FTP_DATA_CONNECT_TIMEOUT_MS)) {
        s_lastError = "Data connection failed";
        client.stop();
        return false;
    }
    
    // Send STOR command
    client.printf("STOR %s\r\n", filename);
    response = readFTPResponse(client);
    Serial.println("[FTP] " + response);
    int code = getFTPCode(response);
    if (code != 150 && code != 125) {
        s_lastError = "STOR command failed";
        dataClient.stop();
        client.stop();
        return false;
    }
    
    // Upload data
    Serial.println("[FTP] Uploading data...");
    size_t totalSent = 0;
    size_t chunkSize = 1024;
    
    while (totalSent < size) {
        size_t remaining = size - totalSent;
        size_t toSend = (remaining < chunkSize) ? remaining : chunkSize;
        
        size_t sent = dataClient.write(buffer + totalSent, toSend);
        totalSent += sent;
        
        // Progress indicator
        if (totalSent % 5120 == 0 || totalSent == size) {
            Serial.printf("[FTP] Sent: %d/%d bytes (%.1f%%)\n", 
                         totalSent, size, (totalSent * 100.0) / size);
        }
        
        delay(1); // Small delay to prevent overwhelming the connection
    }
    
    dataClient.stop();
    Serial.println("[FTP] Data transfer complete");
    
    // Read transfer complete response
    response = readFTPResponse(client, 10000);
    Serial.println("[FTP] " + response);
    if (getFTPCode(response) != 226) {
        s_lastError = "Transfer not confirmed";
        client.stop();
        return false;
    }
    
    // Quit
    client.print("QUIT\r\n");
    readFTPResponse(client);
    client.stop();
    
    Serial.printf("[FTP] Upload complete: %s (%d bytes)\n", filename, totalSent);
    s_lastError = "";
    return true;
}

String ftpGetLastError() {
    return s_lastError;
}
