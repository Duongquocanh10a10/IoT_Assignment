#include "camera_handler.h"

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

static CameraStatus g_camStatus = {false, "UNKNOWN", 0, 0, 0};

static const char* pidToName(uint16_t pid) {
    switch (pid) {
        case OV2640_PID: return "OV2640";
        case OV3660_PID: return "OV3660";
        case OV5640_PID: return "OV5640";
#ifdef OV5660_PID
        case OV5660_PID: return "OV5660";
#endif
        default:         return "OTHER_SENSOR";
    }
}

bool initCameraModule() {
    camera_config_t config{};
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0       = Y2_GPIO_NUM;
    config.pin_d1       = Y3_GPIO_NUM;
    config.pin_d2       = Y4_GPIO_NUM;
    config.pin_d3       = Y5_GPIO_NUM;
    config.pin_d4       = Y6_GPIO_NUM;
    config.pin_d5       = Y7_GPIO_NUM;
    config.pin_d6       = Y8_GPIO_NUM;
    config.pin_d7       = Y9_GPIO_NUM;
    config.pin_xclk     = XCLK_GPIO_NUM;
    config.pin_pclk     = PCLK_GPIO_NUM;
    config.pin_vsync    = VSYNC_GPIO_NUM;
    config.pin_href     = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn     = PWDN_GPIO_NUM;
    config.pin_reset    = RESET_GPIO_NUM;
    config.xclk_freq_hz = CAM_XCLK_FREQ_HZ;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        config.frame_size   = CAM_DEFAULT_FRAMESIZE;
        config.jpeg_quality = CAM_DEFAULT_QUALITY;
        config.fb_count     = 1;
        config.fb_location  = CAMERA_FB_IN_PSRAM;
        config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
    } else {
        Serial.println("[Camera] WARNING: PSRAM not detected! Falling back to QVGA in DRAM.");
        config.frame_size   = FRAMESIZE_QVGA;
        config.jpeg_quality = 16;
        config.fb_count     = 1;
        config.fb_location  = CAMERA_FB_IN_DRAM;
        config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("[Camera] INIT FAILED! esp_err=0x%x\n", err);
        Serial.println("  Tip: Check FPC ribbon cable seating & verify PSRAM OPI flags in platformio.ini.");
        g_camStatus.initialized = false;
        return false;
    }

    sensor_t* s = esp_camera_sensor_get();
    if (s != nullptr) {
        g_camStatus.sensor_pid  = s->id.PID;
        g_camStatus.sensor_name = pidToName(s->id.PID);

        // OV3660 ships vertically inverted on most ESP32-S3 N16R8 CAM boards
        if (s->id.PID == OV3660_PID) {
            s->set_vflip(s, 1);
            s->set_brightness(s, 1);
            s->set_saturation(s, 0);
        }
        // Good outdoor/indoor greenhouse color balance
        s->set_whitebal(s, 1);
        s->set_awb_gain(s, 1);
        s->set_exposure_ctrl(s, 1);
        s->set_gain_ctrl(s, 1);
    }

    g_camStatus.initialized = true;
    Serial.printf("[Camera] INIT OK | Sensor: %s (PID=0x%04X) | PSRAM: %s (%u KB)\n",
                  g_camStatus.sensor_name,
                  g_camStatus.sensor_pid,
                  psramFound() ? "YES" : "NO",
                  ESP.getPsramSize() / 1024);
    return true;
}

CameraStatus getCameraStatus() {
    return g_camStatus;
}

camera_fb_t* captureFreshFrame(uint32_t& captureMsOut) {
    if (!g_camStatus.initialized) {
        captureMsOut = 0;
        return nullptr;
    }
    uint32_t t0 = millis();
    camera_fb_t* fb = esp_camera_fb_get();
    captureMsOut = millis() - t0;
    if (fb != nullptr) {
        g_camStatus.last_capture_ms  = captureMsOut;
        g_camStatus.last_frame_bytes = fb->len;
    }
    return fb;
}

bool setCameraControl(const String& var, int val) {
    sensor_t* s = esp_camera_sensor_get();
    if (!s) return false;
    if (var == "vflip")     return s->set_vflip(s, val) == 0;
    if (var == "hmirror")   return s->set_hmirror(s, val) == 0;
    if (var == "quality")   return s->set_quality(s, constrain(val, 4, 63)) == 0;
    if (var == "framesize") return s->set_framesize(s, static_cast<framesize_t>(val)) == 0;
    return false;
}
