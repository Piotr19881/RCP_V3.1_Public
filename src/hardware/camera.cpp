#include "camera.h"
#include "../../include/config.h"
#include "esp_camera.h"
#include "esp_task_wdt.h"  // For watchdog management

static camera_fb_t* s_fb = NULL;
static bool s_cameraInitialized = false;

bool cameraInit() {
#if CONFIG_ENABLE_CAMERA == 0
    Serial.println("[CAMERA] Camera disabled in config.h (CONFIG_ENABLE_CAMERA=0)");
    return false;
#endif

    Serial.println("[CAMERA] Starting initialization...");
    
    // Feed watchdog to prevent reset during init
    esp_task_wdt_reset();
    
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = CAM_D0;
    config.pin_d1 = CAM_D1;
    config.pin_d2 = CAM_D2;
    config.pin_d3 = CAM_D3;
    config.pin_d4 = CAM_D4;
    config.pin_d5 = CAM_D5;
    config.pin_d6 = CAM_D6;
    config.pin_d7 = CAM_D7;
    config.pin_xclk = CAM_XCLK;
    config.pin_pclk = CAM_PCLK;
    config.pin_vsync = CAM_VSYNC;
    config.pin_href = CAM_HSYNC;
    config.pin_sccb_sda = CAM_SIOD;  // Updated from pin_sscb_sda
    config.pin_sccb_scl = CAM_SIOC;  // Updated from pin_sscb_scl
    config.pin_pwdn = -1;
    config.pin_reset = -1;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;
    
    // Check PSRAM availability and configure accordingly
    Serial.println("[CAMERA] Checking PSRAM...");
    if (psramFound()) {
        Serial.printf("[CAMERA] PSRAM detected: %.2f MB\n", ESP.getPsramSize() / 1024.0 / 1024.0);
        config.frame_size = FRAMESIZE_QVGA;  // 320x240 with PSRAM
        config.jpeg_quality = 12;
        config.fb_count = 2;  // Double buffer
        config.fb_location = CAMERA_FB_IN_PSRAM;
    } else {
        Serial.println("[CAMERA] No PSRAM - using DRAM");
        config.frame_size = FRAMESIZE_QQVGA;  // 160x120 without PSRAM
        config.jpeg_quality = 15;
        config.fb_count = 1;  // Single buffer
        config.fb_location = CAMERA_FB_IN_DRAM;
    }
    config.grab_mode = CAMERA_GRAB_LATEST;
    
    // Feed watchdog before long camera init
    Serial.println("[CAMERA] Calling esp_camera_init()...");
    esp_task_wdt_reset();
    
    // Initialize camera
    esp_err_t err = esp_camera_init(&config);
    
    // Feed watchdog after init attempt
    esp_task_wdt_reset();
    
    if (err != ESP_OK) {
        Serial.printf("[CAMERA] Init failed: 0x%x (", err);
        switch(err) {
            case ESP_ERR_NOT_FOUND: Serial.print("NOT_FOUND - Check pins/hardware"); break;
            case ESP_ERR_NO_MEM: Serial.print("NO_MEM"); break;
            case ESP_ERR_INVALID_ARG: Serial.print("INVALID_ARG"); break;
            case ESP_ERR_INVALID_STATE: Serial.print("INVALID_STATE"); break;
            case ESP_FAIL: Serial.print("GENERAL_FAIL"); break;
            default: Serial.print("UNKNOWN"); break;
        }
        Serial.println(")");
        return false;
    }
    
    Serial.println("[CAMERA] esp_camera_init() successful");
    
    // Get sensor settings
    sensor_t* s = esp_camera_sensor_get();
    if (s == NULL) {
        Serial.println("[CAMERA] Failed to get sensor");
        return false;
    }
    
    // Optimize for small file size
    s->set_brightness(s, 0);     // -2 to 2
    s->set_contrast(s, 0);       // -2 to 2
    s->set_saturation(s, -2);    // -2 to 2 (lower = smaller file)
    s->set_quality(s, 15);       // 0-63 (higher = lower quality, smaller file)
    s->set_whitebal(s, 1);       // white balance
    s->set_awb_gain(s, 1);       // auto white balance gain
    s->set_wb_mode(s, 0);        // 0-4
    
    const char* resolution = psramFound() ? "QVGA 320x240 in PSRAM" : "QQVGA 160x120 in DRAM";
    Serial.printf("[CAMERA] Camera initialized successfully: %s\n", resolution);
    s_cameraInitialized = true;
    return true;
}

bool cameraTakePhoto() {
    if (!s_cameraInitialized) {
        Serial.println("[CAMERA] Camera not initialized");
        return false;
    }
    
    // Free previous buffer if exists
    if (s_fb) {
        esp_camera_fb_return(s_fb);
        s_fb = NULL;
    }
    
    // Take photo
    Serial.println("[CAMERA] Taking photo...");
    s_fb = esp_camera_fb_get();
    
    if (!s_fb) {
        Serial.println("[CAMERA] Failed to capture image");
        return false;
    }
    
    Serial.printf("[CAMERA] Photo captured: %d bytes, format: %d\n", s_fb->len, s_fb->format);
    return true;
}

uint8_t* cameraGetBuffer() {
    if (s_fb) {
        return s_fb->buf;
    }
    return NULL;
}

size_t cameraGetBufferSize() {
    if (s_fb) {
        return s_fb->len;
    }
    return 0;
}

void cameraFreeBuffer() {
    if (s_fb) {
        esp_camera_fb_return(s_fb);
        s_fb = NULL;
    }
}

bool cameraIsInitialized() {
    return s_cameraInitialized;
}
