#include "camera_handler.h"
#include <ArduinoJson.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

static CameraStatus g_camStatus = {false, "UNKNOWN", 0, 0, 0, 0, 0};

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

void applyDefaultCameraSettings() {
    sensor_t* s = esp_camera_sensor_get();
    if (!s) return;

    // Default to VGA (640x480) for crisp & fast YOLOv8n inference; user can switch up to FHD live
    s->set_framesize(s, CAM_DEFAULT_FRAMESIZE);
    s->set_quality(s, CAM_DEFAULT_QUALITY);
    s->set_brightness(s, 0);
    s->set_contrast(s, 0);
    s->set_saturation(s, 0);
    s->set_sharpness(s, 0);
    s->set_special_effect(s, 0);
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
    s->set_wb_mode(s, 0);
    s->set_exposure_ctrl(s, 1);
    s->set_aec2(s, 1);
    s->set_ae_level(s, 0);
    s->set_gain_ctrl(s, 1);
    s->set_gainceiling(s, GAINCEILING_8X);
    s->set_bpc(s, 1);
    s->set_wpc(s, 1);
    s->set_raw_gma(s, 1);
    s->set_lenc(s, 1);
    s->set_hmirror(s, 0);
    s->set_vflip(s, (s->id.PID == OV3660_PID) ? 1 : 0);
    s->set_dcw(s, 1);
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
        // Allocate PSRAM framebuffer up to FHD (1920x1080) so live resolution switching works cleanly
        config.frame_size   = FRAMESIZE_FHD;
        config.jpeg_quality = 10;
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
        g_camStatus.initialized = false;
        return false;
    }

    sensor_t* s = esp_camera_sensor_get();
    if (s != nullptr) {
        g_camStatus.sensor_pid  = s->id.PID;
        g_camStatus.sensor_name = pidToName(s->id.PID);
        applyDefaultCameraSettings();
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
        g_camStatus.last_width       = fb->width;
        g_camStatus.last_height      = fb->height;
    }
    return fb;
}

bool setCameraControl(const String& var, int val) {
    sensor_t* s = esp_camera_sensor_get();
    if (!s) return false;

    if (var == "reset") {
        applyDefaultCameraSettings();
        return true;
    }
    if (var == "framesize")      return s->set_framesize(s, static_cast<framesize_t>(val)) == 0;
    if (var == "quality")        return s->set_quality(s, constrain(val, 4, 63)) == 0;
    if (var == "brightness")     return s->set_brightness(s, constrain(val, -2, 2)) == 0;
    if (var == "contrast")       return s->set_contrast(s, constrain(val, -2, 2)) == 0;
    if (var == "saturation")     return s->set_saturation(s, constrain(val, -2, 2)) == 0;
    if (var == "sharpness")      return s->set_sharpness(s, constrain(val, -2, 2)) == 0;
    if (var == "special_effect") return s->set_special_effect(s, constrain(val, 0, 6)) == 0;
    if (var == "awb")            return s->set_whitebal(s, val ? 1 : 0) == 0;
    if (var == "awb_gain")       return s->set_awb_gain(s, val ? 1 : 0) == 0;
    if (var == "wb_mode")        return s->set_wb_mode(s, constrain(val, 0, 4)) == 0;
    if (var == "aec")            return s->set_exposure_ctrl(s, val ? 1 : 0) == 0;
    if (var == "aec2")           return s->set_aec2(s, val ? 1 : 0) == 0;
    if (var == "ae_level")       return s->set_ae_level(s, constrain(val, -2, 2)) == 0;
    if (var == "aec_value")      return s->set_aec_value(s, constrain(val, 0, 1200)) == 0;
    if (var == "agc")            return s->set_gain_ctrl(s, val ? 1 : 0) == 0;
    if (var == "agc_gain")       return s->set_agc_gain(s, constrain(val, 0, 30)) == 0;
    if (var == "gainceiling")    return s->set_gainceiling(s, static_cast<gainceiling_t>(constrain(val, 0, 6))) == 0;
    if (var == "bpc")            return s->set_bpc(s, val ? 1 : 0) == 0;
    if (var == "wpc")            return s->set_wpc(s, val ? 1 : 0) == 0;
    if (var == "raw_gma")        return s->set_raw_gma(s, val ? 1 : 0) == 0;
    if (var == "lenc")           return s->set_lenc(s, val ? 1 : 0) == 0;
    if (var == "hmirror")        return s->set_hmirror(s, val ? 1 : 0) == 0;
    if (var == "vflip")          return s->set_vflip(s, val ? 1 : 0) == 0;
    if (var == "dcw")            return s->set_dcw(s, val ? 1 : 0) == 0;
    if (var == "colorbar")       return s->set_colorbar(s, val ? 1 : 0) == 0;
    return false;
}

String getCameraStatusJson() {
    JsonDocument doc;
    sensor_t* s = esp_camera_sensor_get();
    doc["sensor"]      = g_camStatus.sensor_name;
    doc["initialized"] = g_camStatus.initialized;
    if (s) {
        doc["framesize"]      = s->status.framesize;
        doc["quality"]        = s->status.quality;
        doc["brightness"]     = s->status.brightness;
        doc["contrast"]       = s->status.contrast;
        doc["saturation"]     = s->status.saturation;
        doc["sharpness"]      = s->status.sharpness;
        doc["special_effect"] = s->status.special_effect;
        doc["awb"]            = s->status.awb;
        doc["awb_gain"]       = s->status.awb_gain;
        doc["wb_mode"]        = s->status.wb_mode;
        doc["aec"]            = s->status.aec;
        doc["aec2"]           = s->status.aec2;
        doc["ae_level"]       = s->status.ae_level;
        doc["aec_value"]      = s->status.aec_value;
        doc["agc"]            = s->status.agc;
        doc["agc_gain"]       = s->status.agc_gain;
        doc["gainceiling"]    = s->status.gainceiling;
        doc["bpc"]            = s->status.bpc;
        doc["wpc"]            = s->status.wpc;
        doc["raw_gma"]        = s->status.raw_gma;
        doc["lenc"]           = s->status.lenc;
        doc["hmirror"]        = s->status.hmirror;
        doc["vflip"]          = s->status.vflip;
        doc["dcw"]            = s->status.dcw;
        doc["colorbar"]       = s->status.colorbar;
    }
    String out;
    serializeJson(doc, out);
    return out;
}
