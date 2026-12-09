#pragma once
#include <Arduino.h>
#include <esp_camera.h>

struct CameraStatus {
    bool        initialized;
    const char* sensor_name;
    uint16_t    sensor_pid;
    uint32_t    last_capture_ms;
    size_t      last_frame_bytes;
    uint16_t    last_width;
    uint16_t    last_height;
};

bool initCameraModule();
void applyDefaultCameraSettings();
CameraStatus getCameraStatus();
camera_fb_t* captureFreshFrame(uint32_t& captureMsOut);
bool setCameraControl(const String& var, int val);
String getCameraStatusJson();
