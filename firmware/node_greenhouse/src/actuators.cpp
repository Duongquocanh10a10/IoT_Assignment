#include "actuators.h"
#include <Adafruit_NeoPixel.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

static Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
static ActuatorState g_state{};

static void writeRelay(int pin, bool on) {
#if RELAY_ACTIVE_LOW
    digitalWrite(pin, on ? LOW : HIGH);
#else
    digitalWrite(pin, on ? HIGH : LOW);
#endif
}

static void writeFanRelay(bool on) {
    writeRelay(PIN_RELAY_FAN, on);
#ifdef PIN_RELAY_FAN_ALT
  #if PIN_RELAY_FAN_ALT >= 0
    writeRelay(PIN_RELAY_FAN_ALT, on);
  #endif
#endif
}

void initActuators() {
    pinMode(PIN_RELAY_PUMP, OUTPUT);
    pinMode(PIN_RELAY_FAN, OUTPUT);
#ifdef PIN_RELAY_FAN_ALT
  #if PIN_RELAY_FAN_ALT >= 0
    pinMode(PIN_RELAY_FAN_ALT, OUTPUT);
  #endif
#endif
    pinMode(PIN_BUZZER, OUTPUT);
    writeRelay(PIN_RELAY_PUMP, false);
    writeFanRelay(false);
    digitalWrite(PIN_BUZZER, LOW);
#if PIN_LED_BUILTIN != PIN_NEOPIXEL
    pinMode(PIN_LED_BUILTIN, OUTPUT);
    digitalWrite(PIN_LED_BUILTIN, LOW);
#endif

    pixel.begin();
    pixel.setBrightness(40);
    pixel.clear();
    pixel.show();

    g_state = {};
    Serial.printf("[Actuators] Pump=GPIO%d, Fan=GPIO%d (Active%s), Buzzer=GPIO%d, NeoPixel=GPIO%d\n",
                  PIN_RELAY_PUMP, PIN_RELAY_FAN, RELAY_ACTIVE_LOW ? "LOW" : "HIGH",
                  PIN_BUZZER, PIN_NEOPIXEL);
}

void setPump(bool on, uint16_t duration_sec) {
    if (on) {
        uint16_t safeSec = (duration_sec == 0 || duration_sec > MAX_PUMP_RUN_SEC)
                               ? MAX_PUMP_RUN_SEC
                               : duration_sec;
        g_state.pump = true;
        g_state.pump_off_at_ms = millis() + (static_cast<uint32_t>(safeSec) * 1000UL);
        writeRelay(PIN_RELAY_PUMP, true);
        Serial.printf("[Actuators] PUMP -> ON (auto-off in %us)\n", safeSec);
    } else {
        g_state.pump = false;
        g_state.pump_off_at_ms = 0;
        writeRelay(PIN_RELAY_PUMP, false);
        Serial.println("[Actuators] PUMP -> OFF");
    }
}

void setFan(bool on, uint16_t duration_sec) {
    g_state.fan = on;
    writeFanRelay(on);
    if (on && duration_sec > 0) {
        g_state.fan_off_at_ms = millis() + (static_cast<uint32_t>(duration_sec) * 1000UL);
        Serial.printf("[Actuators] FAN  -> ON (auto-off in %us)\n", duration_sec);
    } else {
        g_state.fan_off_at_ms = 0;
        Serial.printf("[Actuators] FAN  -> %s\n", on ? "ON" : "OFF");
    }
}

void setGrowLed(uint8_t mode) {
    g_state.led_mode = mode % 5;
    g_state.led = (g_state.led_mode != 0);
#if PIN_LED_BUILTIN != PIN_NEOPIXEL
    digitalWrite(PIN_LED_BUILTIN, g_state.led ? HIGH : LOW);
#endif

    uint32_t color = 0;
    const char* name = "OFF";
    switch (g_state.led_mode) {
        case 1: color = pixel.Color(255, 0, 0);     name = "RED";        break;
        case 2: color = pixel.Color(0, 255, 0);     name = "GREEN";      break;
        case 3: color = pixel.Color(0, 0, 255);     name = "BLUE";       break;
        case 4: color = pixel.Color(255, 180, 255); name = "GROW_LIGHT"; break;
        default: color = 0;                         name = "OFF";        break;
    }
    pixel.setPixelColor(0, color);
    pixel.show();
    Serial.printf("[Actuators] LED  -> %s\n", name);
}

void beepBuzzer(uint16_t duration_ms) {
    Serial.printf("[Actuators] BUZZER beep (%ums)\n", duration_ms);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(duration_ms);
    digitalWrite(PIN_BUZZER, LOW);
}

void allActuatorsOff() {
    setPump(false);
    setFan(false);
    setGrowLed(0);
    digitalWrite(PIN_BUZZER, LOW);
}

void updateActuatorTimers() {
    uint32_t now = millis();
    if (g_state.pump && g_state.pump_off_at_ms != 0 && static_cast<int32_t>(now - g_state.pump_off_at_ms) >= 0) {
        Serial.println("[Actuators] PUMP safety timer reached -> turning OFF");
        setPump(false);
    }
    if (g_state.fan && g_state.fan_off_at_ms != 0 && static_cast<int32_t>(now - g_state.fan_off_at_ms) >= 0) {
        Serial.println("[Actuators] FAN timer reached -> turning OFF");
        setFan(false);
    }
}

ActuatorState getActuatorState() {
    return g_state;
}
