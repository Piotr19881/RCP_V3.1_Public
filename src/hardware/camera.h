#ifndef CAMERA_H
#define CAMERA_H

#include <Arduino.h>

// Camera initialization
bool cameraInit();

// Take photo and store in buffer
bool cameraTakePhoto();

// Get photo buffer and size
uint8_t* cameraGetBuffer();
size_t cameraGetBufferSize();

// Free photo buffer
void cameraFreeBuffer();

// Check if camera is initialized
bool cameraIsInitialized();

#endif // CAMERA_H
