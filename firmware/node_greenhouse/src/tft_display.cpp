#include "tft_display.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

#ifndef TFT_ENABLED
  #define TFT_ENABLED 1
#endif
#ifndef PIN_TFT_SCK
  #define PIN_TFT_SCK  8
  #define PIN_TFT_MOSI 9
  #define PIN_TFT_RST  10
  #define PIN_TFT_DC   21
  #define PIN_TFT_CS   38
  #define PIN_TFT_BLK  47
#endif
#ifndef TFT_ROTATION
  #define TFT_ROTATION 1
#endif

// 16-bit RGB565 palette for dark high-contrast greenhouse dashboard
static constexpr uint16_t COL_BG        = 0x0841; // Deep slate
static constexpr uint16_t COL_HEADER    = 0x0328; // Dark emerald
static constexpr uint16_t COL_CARD_BG   = 0x10A2; // Dark panel
static constexpr uint16_t COL_BORDER    = 0x2965; // Muted border
static constexpr uint16_t COL_LABEL     = 0x9CF3; // Soft gray-blue
static constexpr uint16_t COL_TEXT      = 0xFFFF; // White
static constexpr uint16_t COL_TEMP_OK   = 0xFFE0; // Warm yellow-white
static constexpr uint16_t COL_TEMP_HOT  = 0xF9A6; // Alert coral red
static constexpr uint16_t COL_HUM       = 0x5E7F; // Sky blue
static constexpr uint16_t COL_SOIL_OK   = 0x3EE9; // Healthy green
static constexpr uint16_t COL_SOIL_DRY  = 0xFBA0; // Dry orange
static constexpr uint16_t COL_LIGHT     = 0xFEA0; // Amber gold
static constexpr uint16_t COL_OFF_BG    = 0x2104; // Pill OFF fill
static constexpr uint16_t COL_OFF_TXT   = 0x7BEF; // Pill OFF text
static constexpr uint16_t COL_PUMP_ON   = 0x04DF; // Cyan-blue
static constexpr uint16_t COL_FAN_ON    = 0x1D89; // Emerald green
static constexpr uint16_t COL_AUTO_BG   = 0x1C67; // AUTO badge
static constexpr uint16_t COL_MAN_BG    = 0xC300; // MANUAL badge
static constexpr uint16_t COL_FOOTER_BG = 0x1082; // Footer bar
static constexpr uint16_t COL_DIM       = 0x6B4D; // Offline / muted

// Use Software SPI constructor to avoid Adafruit_ST77xx's hardcoded 32MHz
// SPI_DEFAULT_FREQ during initR() (ST7735S max spec is 15MHz; 32MHz over
// jumper wires causes blank white backlight). Partial diff-redraw keeps
// updates < 5ms with zero flicker.
static Adafruit_ST7735 g_tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_MOSI, PIN_TFT_SCK, PIN_TFT_RST);
static bool g_tftReady = false;
static bool g_layoutDrawn = false;
static uint8_t g_tabProfileIdx = 0; // 0=BLACKTAB (verified crisp on hardware), 1=GREENTAB, 2=REDTAB, 3=ST7735B

// Cached strings/states for zero-flicker incremental redraw
struct TftCache {
    bool     valid = false;
    String   tempStr;
    uint16_t tempCol = 0;
    String   humStr;
    uint16_t humCol = 0;
    String   soilStr;
    uint16_t soilCol = 0;
    String   lightStr;
    bool     pump = false;
    bool     fan = false;
    uint8_t  ledMode = 255;
    uint8_t  mode = 255;
    uint8_t  linkState = 255; // 0=init, 1=ok, 2=fail
    String   footerStr;
};

static TftCache g_cache{};

static void hardwareResetTft() {
    if (PIN_TFT_RST >= 0) {
        pinMode(PIN_TFT_RST, OUTPUT);
        digitalWrite(PIN_TFT_RST, HIGH);
        delay(50);
        digitalWrite(PIN_TFT_RST, LOW);
        delay(80);
        digitalWrite(PIN_TFT_RST, HIGH);
        delay(180);
    }
}

static void applyTabInit(uint8_t profileIdx) {
    hardwareResetTft();

    const char* name = "BLACKTAB";
    if (profileIdx == 1) {
        name = "GREENTAB";
        g_tft.initR(INITR_GREENTAB);
    } else if (profileIdx == 2) {
        name = "REDTAB";
        g_tft.initR(INITR_REDTAB);
    } else if (profileIdx == 3) {
        name = "ST7735B";
        g_tft.initB();
    } else {
        g_tft.initR(INITR_BLACKTAB);
    }

    g_tft.setRotation(TFT_ROTATION);
    g_tft.setTextWrap(false);
    g_layoutDrawn = false;
    g_cache.valid = false;

    Serial.printf("[TFT ST7735] Init %s (SoftSPI 160x128 rot=%d) SCK=GPIO%d MOSI=GPIO%d RST=GPIO%d DC=GPIO%d CS=GPIO%d BLK=GPIO%d\n",
                  name, TFT_ROTATION, PIN_TFT_SCK, PIN_TFT_MOSI, PIN_TFT_RST,
                  PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_BLK);
}

void initTftDisplay() {
#if !TFT_ENABLED
    return;
#else
    if (PIN_TFT_BLK >= 0) {
        pinMode(PIN_TFT_BLK, OUTPUT);
        digitalWrite(PIN_TFT_BLK, HIGH); // Backlight ON
    }

    applyTabInit(g_tabProfileIdx);
    g_tftReady = true;
#endif
}

void reinitTftDisplay() {
#if !TFT_ENABLED
    return;
#else
    if (!g_tftReady) {
        initTftDisplay();
        return;
    }
    // Wait for mechanical relay coil switching transient / 3.3V dip to settle
    delay(80);
    applyTabInit(g_tabProfileIdx);
    drawTftStaticLayout();
#endif
}

void showTftBootStatus(const char* line1, const char* line2) {
#if !TFT_ENABLED
    (void)line1; (void)line2;
    return;
#else
    if (!g_tftReady) return;
    g_layoutDrawn = false;
    g_cache.valid = false;

    g_tft.fillScreen(COL_BG);
    g_tft.fillRect(0, 0, 160, 24, COL_HEADER);
    g_tft.setTextSize(1);
    g_tft.setTextColor(COL_TEXT);
    g_tft.setCursor(16, 8);
    g_tft.print("HCMUT IoT - NODE 1");

    g_tft.drawRoundRect(6, 32, 148, 86, 6, COL_BORDER);
    g_tft.setTextSize(1);
    g_tft.setTextColor(COL_SOIL_OK);
    g_tft.setCursor(16, 52);
    g_tft.print(line1 ? line1 : "");

    if (line2) {
        g_tft.setTextColor(COL_LABEL);
        g_tft.setCursor(16, 74);
        g_tft.print(line2);
    }
#endif
}

void drawTftStaticLayout() {
#if !TFT_ENABLED
    return;
#else
    if (!g_tftReady) return;

    g_tft.fillScreen(COL_BG);

    // 1. Top Header Bar (y=0..17)
    g_tft.fillRect(0, 0, 160, 18, COL_HEADER);
    g_tft.setTextSize(1);
    g_tft.setTextColor(COL_TEXT);
    g_tft.setCursor(5, 5);
    g_tft.print("GREENHOUSE N1");

    // 2. Four Sensor Cards (2x2 Grid)
    // Card 1: TEMP (x=2..78, y=21..53)
    g_tft.fillRoundRect(2, 21, 76, 32, 4, COL_CARD_BG);
    g_tft.drawRoundRect(2, 21, 76, 32, 4, COL_BORDER);
    g_tft.setTextSize(1);
    g_tft.setTextColor(COL_LABEL);
    g_tft.setCursor(7, 24);
    g_tft.print("TEMP");

    // Card 2: HUM (x=82..158, y=21..53)
    g_tft.fillRoundRect(82, 21, 76, 32, 4, COL_CARD_BG);
    g_tft.drawRoundRect(82, 21, 76, 32, 4, COL_BORDER);
    g_tft.setCursor(87, 24);
    g_tft.print("HUMIDITY");

    // Card 3: SOIL (x=2..78, y=56..88)
    g_tft.fillRoundRect(2, 56, 76, 32, 4, COL_CARD_BG);
    g_tft.drawRoundRect(2, 56, 76, 32, 4, COL_BORDER);
    g_tft.setCursor(7, 59);
    g_tft.print("SOIL");

    // Card 4: LIGHT (x=82..158, y=56..88)
    g_tft.fillRoundRect(82, 56, 76, 32, 4, COL_CARD_BG);
    g_tft.drawRoundRect(82, 56, 76, 32, 4, COL_BORDER);
    g_tft.setCursor(87, 59);
    g_tft.print("LIGHT");

    // 3. Footer Bar (y=114..127)
    g_tft.fillRect(0, 114, 160, 14, COL_FOOTER_BG);
    g_tft.drawFastHLine(0, 113, 160, COL_BORDER);

    g_layoutDrawn = true;
    g_cache.valid = false;
#endif
}

static void drawCardValue(int x, int y, const String& text, uint16_t color) {
    g_tft.fillRect(x, y, 70, 16, COL_CARD_BG);
    g_tft.setTextSize(2);
    g_tft.setTextColor(color, COL_CARD_BG);
    g_tft.setCursor(x, y);
    g_tft.print(text);
}

static void drawActuatorPill(int x, int y, int w, int h, const char* label, bool on, uint16_t onBg, uint16_t onTxt = COL_TEXT) {
    uint16_t bg  = on ? onBg : COL_OFF_BG;
    uint16_t txt = on ? onTxt : COL_OFF_TXT;
    g_tft.fillRoundRect(x, y, w, h, 4, bg);
    g_tft.drawRoundRect(x, y, w, h, 4, on ? COL_TEXT : COL_BORDER);
    g_tft.setTextSize(1);
    g_tft.setTextColor(txt, bg);
    int textW = static_cast<int>(strlen(label)) * 6;
    int tx = x + (w - textW) / 2;
    int ty = y + (h - 8) / 2;
    g_tft.setCursor(tx, ty);
    g_tft.print(label);
}

void updateTftDisplay(const SensorReading& reading,
                      const ActuatorState& act,
                      uint8_t mode,
                      const ControlThresholds& thresholds,
                      const EspNowStats& espnow,
                      const String& ipStr,
                      bool forceRedraw) {
#if !TFT_ENABLED
    (void)reading; (void)act; (void)mode; (void)thresholds; (void)espnow; (void)ipStr; (void)forceRedraw;
    return;
#else
    if (!g_tftReady) return;
    if (!g_layoutDrawn || forceRedraw) {
        drawTftStaticLayout();
    }

    // 1. Header: Mode badge + ESP-NOW link dot
    uint8_t linkState = 0;
    if (espnow.ready) {
        if (espnow.tx_ok > 0 && espnow.tx_fail == 0) linkState = 1;
        else if (espnow.tx_fail > 0) linkState = 2;
    }

    if (!g_cache.valid || g_cache.mode != mode || g_cache.linkState != linkState) {
        bool isAuto = (mode == MODE_AUTO);
        uint16_t badgeBg = isAuto ? COL_AUTO_BG : COL_MAN_BG;
        g_tft.fillRoundRect(102, 2, 42, 14, 3, badgeBg);
        g_tft.setTextSize(1);
        g_tft.setTextColor(COL_TEXT, badgeBg);
        g_tft.setCursor(isAuto ? 111 : 108, 5);
        g_tft.print(isAuto ? "AUTO" : "MAN ");

        uint16_t dotCol = (linkState == 1) ? 0x07E0 : ((linkState == 2) ? 0xF800 : 0xFFE0);
        g_tft.fillCircle(152, 9, 4, dotCol);
        g_cache.mode = mode;
        g_cache.linkState = linkState;
    }

    // 2. Sensor Card 1: TEMP
    String tempStr;
    uint16_t tempCol = COL_DIM;
    if (reading.sht20_ok) {
        char buf[10];
        snprintf(buf, sizeof(buf), "%.1fC", reading.temperature);
        tempStr = buf;
        tempCol = (reading.temperature >= thresholds.temp_high_c) ? COL_TEMP_HOT : COL_TEMP_OK;
    } else {
        tempStr = "--.-C";
        tempCol = COL_DIM;
    }
    if (!g_cache.valid || g_cache.tempStr != tempStr || g_cache.tempCol != tempCol) {
        drawCardValue(6, 35, tempStr, tempCol);
        g_cache.tempStr = tempStr;
        g_cache.tempCol = tempCol;
    }

    // 3. Sensor Card 2: HUM
    String humStr;
    uint16_t humCol = COL_DIM;
    if (reading.sht20_ok) {
        char buf[10];
        if (reading.humidity >= 99.95f) snprintf(buf, sizeof(buf), "100%%");
        else snprintf(buf, sizeof(buf), "%.1f%%", reading.humidity);
        humStr = buf;
        humCol = COL_HUM;
    } else {
        humStr = "--.-%";
        humCol = COL_DIM;
    }
    if (!g_cache.valid || g_cache.humStr != humStr || g_cache.humCol != humCol) {
        drawCardValue(86, 35, humStr, humCol);
        g_cache.humStr = humStr;
        g_cache.humCol = humCol;
    }

    // 4. Sensor Card 3: SOIL
    String soilStr = String(reading.soil_pct) + "%";
    uint16_t soilCol = (reading.soil_pct < thresholds.soil_low_pct) ? COL_SOIL_DRY : COL_SOIL_OK;
    if (!g_cache.valid || g_cache.soilStr != soilStr || g_cache.soilCol != soilCol) {
        drawCardValue(6, 70, soilStr, soilCol);
        g_cache.soilStr = soilStr;
        g_cache.soilCol = soilCol;
    }

    // 5. Sensor Card 4: LIGHT
    String lightStr = String(reading.light_pct) + "%";
    if (!g_cache.valid || g_cache.lightStr != lightStr) {
        drawCardValue(86, 70, lightStr, COL_LIGHT);
        g_cache.lightStr = lightStr;
    }

    // 6. Actuator Pills (y=92..110)
    if (!g_cache.valid || g_cache.pump != act.pump) {
        drawActuatorPill(2, 92, 50, 18, act.pump ? "PUMP ON" : "PUMP", act.pump, COL_PUMP_ON, 0x0000);
        g_cache.pump = act.pump;
    }
    if (!g_cache.valid || g_cache.fan != act.fan) {
        drawActuatorPill(55, 92, 50, 18, act.fan ? "FAN ON" : "FAN", act.fan, COL_FAN_ON, 0x0000);
        g_cache.fan = act.fan;
    }
    if (!g_cache.valid || g_cache.ledMode != act.led_mode) {
        uint16_t ledBg = COL_OFF_BG;
        const char* ledTxt = "LED";
        switch (act.led_mode) {
            case 1: ledBg = 0xD000; ledTxt = "LED:R"; break;
            case 2: ledBg = 0x05A0; ledTxt = "LED:G"; break;
            case 3: ledBg = 0x02BF; ledTxt = "LED:B"; break;
            case 4: ledBg = 0xB19F; ledTxt = "GROW";  break;
            default: break;
        }
        drawActuatorPill(108, 92, 50, 18, ledTxt, act.led_mode != 0, ledBg, COL_TEXT);
        g_cache.ledMode = act.led_mode;
    }

    // 7. Bottom Footer (IP left + ESP-NOW TX right)
    String txStr = "TX:" + String(static_cast<unsigned long>(espnow.tx_ok));
    String footerStr = ipStr + "|" + txStr;
    if (!g_cache.valid || g_cache.footerStr != footerStr) {
        g_tft.fillRect(0, 114, 160, 14, COL_FOOTER_BG);
        g_tft.setTextSize(1);
        g_tft.setTextColor(COL_LABEL, COL_FOOTER_BG);
        g_tft.setCursor(3, 117);
        g_tft.print(ipStr);
        int txX = 157 - static_cast<int>(txStr.length()) * 6;
        if (txX < 96) txX = 96;
        g_tft.setTextColor(COL_SOIL_OK, COL_FOOTER_BG);
        g_tft.setCursor(txX, 117);
        g_tft.print(txStr);
        g_cache.footerStr = footerStr;
    }

    g_cache.valid = true;
#endif
}

void cycleTftTabProfile() {
#if !TFT_ENABLED
    return;
#else
    if (!g_tftReady) return;
    g_tabProfileIdx = (g_tabProfileIdx + 1) % 4;
    applyTabInit(g_tabProfileIdx);
    drawTftStaticLayout();
#endif
}
