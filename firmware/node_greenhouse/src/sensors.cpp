#include "sensors.h"
#include <Wire.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// Defensive defaults in case an older local config.h does not define GL5528 macros yet
#ifndef PIN_LIGHT_ADC
  #define PIN_LIGHT_ADC    2
#endif
#ifndef LIGHT_ADC_DARK
  #define LIGHT_ADC_DARK   0
#endif
#ifndef LIGHT_ADC_BRIGHT
  #define LIGHT_ADC_BRIGHT 4095
#endif

static HardwareSerial RS485Serial(1);
static uint8_t  g_preferredShtMode  = 1;     // SHT20 XY-MD02 verified: mode 1 = FC04 @ 0x0001
static uint8_t  g_shtConsecFails    = 0;
static uint32_t g_shtRetryAfterMs   = 0;

static constexpr uint8_t  MB_OK              = 0x00;
static constexpr uint8_t  MB_ILLEGAL_FUNC    = 0x01;
static constexpr uint8_t  MB_ILLEGAL_ADDR    = 0x02;
static constexpr uint8_t  MB_ILLEGAL_VAL     = 0x03;
static constexpr uint8_t  MB_SLAVE_FAIL      = 0x04;
static constexpr uint8_t  MB_INVALID_SLAVE   = 0xE0;
static constexpr uint8_t  MB_INVALID_FUNC    = 0xE1;
static constexpr uint8_t  MB_TIMEOUT         = 0xE2;
static constexpr uint8_t  MB_INVALID_CRC     = 0xE3;
static constexpr uint16_t MB_TIMEOUT_MS      = 180; // SHT20 replies in ~25ms; avoids 2s loop stall

static uint16_t modbusCrc16(const uint8_t* buf, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x0001) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

static uint8_t modbusRead2Regs(uint8_t slaveId, uint8_t fc, uint16_t startReg,
                               uint16_t& reg0, uint16_t& reg1, uint16_t timeoutMs = MB_TIMEOUT_MS) {
    while (RS485Serial.available()) RS485Serial.read();

    uint8_t req[8];
    req[0] = slaveId;
    req[1] = fc;
    req[2] = static_cast<uint8_t>(startReg >> 8);
    req[3] = static_cast<uint8_t>(startReg & 0xFF);
    req[4] = 0x00;
    req[5] = 0x02; // 2 registers (Temp + Hum)
    uint16_t crc = modbusCrc16(req, 6);
    req[6] = static_cast<uint8_t>(crc & 0xFF);
    req[7] = static_cast<uint8_t>(crc >> 8);

#if PIN_RS485_DE_RE >= 0
    digitalWrite(PIN_RS485_DE_RE, HIGH);
    delayMicroseconds(50);
#endif
    RS485Serial.write(req, sizeof(req));
    RS485Serial.flush();
#if PIN_RS485_DE_RE >= 0
    delayMicroseconds(50);
    digitalWrite(PIN_RS485_DE_RE, LOW);
#endif

    // Expected normal frame: [slave, fc, byteCount=4, hi0, lo0, hi1, lo1, crcLo, crcHi] = 9 bytes
    // Exception frame:       [slave, fc|0x80, excCode, crcLo, crcHi] = 5 bytes
    uint8_t rx[16];
    size_t idx = 0;
    uint32_t t0 = millis();
    uint32_t lastByteMs = t0;

    while ((millis() - t0) < timeoutMs && idx < sizeof(rx)) {
        if (RS485Serial.available()) {
            rx[idx++] = static_cast<uint8_t>(RS485Serial.read());
            lastByteMs = millis();
            if (idx >= 9) break;
            if (idx == 5 && (rx[1] == (fc | 0x80))) break;
        } else {
            if (idx > 0 && (millis() - lastByteMs) > 25) break;
            delay(1);
        }
    }

    if (idx < 5) return MB_TIMEOUT;
    if (rx[0] != slaveId) return MB_INVALID_SLAVE;

    if (rx[1] == (fc | 0x80)) {
        uint16_t rxCrc = static_cast<uint16_t>(rx[3]) | (static_cast<uint16_t>(rx[4]) << 8);
        if (modbusCrc16(rx, 3) != rxCrc) return MB_INVALID_CRC;
        return rx[2]; // Modbus exception code (0x01..0x04)
    }

    if (rx[1] != fc) return MB_INVALID_FUNC;
    if (idx < 9 || rx[2] != 4) return MB_TIMEOUT;

    uint16_t rxCrc = static_cast<uint16_t>(rx[7]) | (static_cast<uint16_t>(rx[8]) << 8);
    if (modbusCrc16(rx, 7) != rxCrc) return MB_INVALID_CRC;

    reg0 = (static_cast<uint16_t>(rx[3]) << 8) | rx[4];
    reg1 = (static_cast<uint16_t>(rx[5]) << 8) | rx[6];
    return MB_OK;
}

static const char* modbusErrorName(uint8_t code) {
    switch (code) {
        case MB_OK:            return "OK";
        case MB_ILLEGAL_FUNC:  return "IllegalFunction(0x01)";
        case MB_ILLEGAL_ADDR:  return "IllegalDataAddress(0x02)";
        case MB_ILLEGAL_VAL:   return "IllegalDataValue(0x03)";
        case MB_SLAVE_FAIL:    return "SlaveDeviceFailure(0x04)";
        case MB_INVALID_SLAVE: return "InvalidSlaveID(0xE0)";
        case MB_INVALID_FUNC:  return "InvalidFunction(0xE1)";
        case MB_TIMEOUT:       return "ResponseTimedOut(0xE2)";
        case MB_INVALID_CRC:   return "InvalidCRC(0xE3)";
        default:               return "UnknownError";
    }
}

void initSensors() {
    // 1. RS485 UART1 for industrial SHT20 Modbus RTU (T02)
    RS485Serial.begin(SHT20_MODBUS_BAUDRATE, SERIAL_8N1, PIN_RS485_RX, PIN_RS485_TX);

#if PIN_RS485_DE_RE >= 0
    pinMode(PIN_RS485_DE_RE, OUTPUT);
    digitalWrite(PIN_RS485_DE_RE, LOW);
#endif

    // 2. I2C bus (reserved for optional OLED SSD1306)
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(100000);

    // 3. Analog sensors on ADC1 (safe with Wi-Fi / ESP-NOW enabled)
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_SOIL_MOISTURE_ADC, ADC_11db);
    analogSetPinAttenuation(PIN_LIGHT_ADC, ADC_11db);
    pinMode(PIN_SOIL_MOISTURE_ADC, INPUT);
    pinMode(PIN_LIGHT_ADC, INPUT);

    Serial.printf("[Sensors] RS485 UART1 RX=GPIO%d(D9) TX=GPIO%d(D8) @ %d bps (Slave %d)\n",
                  PIN_RS485_RX, PIN_RS485_TX, SHT20_MODBUS_BAUDRATE, SHT20_MODBUS_SLAVE_ID);
    Serial.printf("[Sensors] Light GL5528 Analog=GPIO%d(A1) (Dark=%d, Bright=%d)\n",
                  PIN_LIGHT_ADC, LIGHT_ADC_DARK, LIGHT_ADC_BRIGHT);
    Serial.printf("[Sensors] Soil Moisture Analog=GPIO%d(A0) (Dry=%d, Wet=%d)\n",
                  PIN_SOIL_MOISTURE_ADC, SOIL_ADC_DRY, SOIL_ADC_WET);
}

void scanI2CBus() {
    Serial.printf("\n[I2C Scan] Scanning SDA=GPIO%d, SCL=GPIO%d...\n", PIN_I2C_SDA, PIN_I2C_SCL);
    int found = 0;
    for (uint8_t addr = 1; addr < 127; addr++) {
        Wire.beginTransmission(addr);
        uint8_t err = Wire.endTransmission();
        if (err == 0) {
            Serial.printf("  -> Found I2C device at 0x%02X", addr);
            if (addr == 0x3C || addr == 0x3D) Serial.print(" (OLED SSD1306)");
            else if (addr == 0x38) Serial.print(" (AHT20/DHT20)");
            else if (addr == 0x23 || addr == 0x5C) Serial.print(" (BH1750)");
            Serial.println();
            found++;
        }
    }
    if (found == 0) {
        Serial.println("  -> No I2C devices connected (normal if OLED is not attached).");
    }
}

void scanAdcPins() {
    const int pins[] = {1, 2, 3, 4};
    const char* names[] = {"A0(GPIO1)", "A1(GPIO2)", "A2(GPIO3)", "A3(GPIO4)"};
    Serial.println("\n[ADC Scan] Reading Analog Grove pins (0-4095):");
    for (int i = 0; i < 4; i++) {
        analogSetPinAttenuation(pins[i], ADC_11db);
        long sum = 0;
        for (int k = 0; k < 10; k++) { sum += analogRead(pins[i]); delay(2); }
        Serial.printf("  %-10s = %4ld\n", names[i], sum / 10);
    }
    Serial.println("  Tip: Cover/shine Light sensor or dip Soil sensor and press 'p' again to see which GPIO changes!");
}

static bool tryReadSHT20Mode(uint8_t mode, float& temp, float& hum, uint8_t& errOut) {
    uint16_t raw0 = 0, raw1 = 0;
    uint8_t res = (mode == 1)
        ? modbusRead2Regs(SHT20_MODBUS_SLAVE_ID, 0x04, 0x0001, raw0, raw1)
        : modbusRead2Regs(SHT20_MODBUS_SLAVE_ID, 0x03, 0x0000, raw0, raw1);

    errOut = res;
    if (res != MB_OK) {
        return false;
    }

    int16_t r0 = static_cast<int16_t>(raw0);
    uint16_t r1 = raw1;

    float t, h;
    if (mode == 1) {
        t = r0 / 10.0f;
        h = r1 / 10.0f;
    } else {
        float cand_t0 = r0 / 10.0f;
        float cand_h1 = r1 / 10.0f;
        float cand_h0 = static_cast<uint16_t>(r0) / 10.0f;
        float cand_t1 = static_cast<int16_t>(r1) / 10.0f;
        if (cand_t0 >= -40.0f && cand_t0 <= 85.0f && cand_h1 >= 0.0f && cand_h1 <= 100.0f) {
            t = cand_t0;
            h = cand_h1;
        } else {
            t = cand_t1;
            h = cand_h0;
        }
    }

    if (t < -40.0f || t > 85.0f || h < 0.0f || h > 100.0f) {
        return false;
    }
    temp = t;
    hum = h;
    return true;
}

void runSHT20Diagnostic() {
    g_shtRetryAfterMs = 0; // Reset offline backoff so next poll probes immediately
    Serial.println("\n[SHT20 Modbus Diagnostic] Testing register layouts on Slave ID " + String(SHT20_MODBUS_SLAVE_ID) + "...");

    struct Probe { const char* name; uint8_t fc; uint16_t reg; };
    const Probe probes[] = {
        {"FC04 InputRegs @ 0x0001 (XY-MD02 standard)", 0x04, 0x0001},
        {"FC04 InputRegs @ 0x0000",                    0x04, 0x0000},
        {"FC03 HoldRegs  @ 0x0000",                    0x03, 0x0000},
        {"FC03 HoldRegs  @ 0x0001",                    0x03, 0x0001},
    };

    for (const auto& p : probes) {
        uint16_t v0 = 0, v1 = 0;
        uint8_t res = modbusRead2Regs(SHT20_MODBUS_SLAVE_ID, p.fc, p.reg, v0, v1, 300);

        Serial.printf("  %-44s -> %s", p.name, modbusErrorName(res));
        if (res == MB_OK) {
            Serial.printf(" | raw0=%u (%.1f), raw1=%u (%.1f)", v0, (int16_t)v0 / 10.0f, v1, v1 / 10.0f);
        }
        Serial.println();
        delay(60);
    }
}

static int readAveragedAdc(int pin) {
    long sum = 0;
    for (int i = 0; i < 10; i++) {
        sum += analogRead(pin);
        delay(1);
    }
    return static_cast<int>(sum / 10);
}

SensorReading readAllSensors() {
    SensorReading r{};

    // 1. SHT20 Modbus RS485 (T02) with fast 180ms timeout + 8s offline backoff
    //    so ESP-NOW command latency & Local Webserver stay < 20ms even if 12V is off.
    uint8_t err = MB_TIMEOUT;
    uint32_t now = millis();
    bool shouldPollSht = (g_shtRetryAfterMs == 0) || (static_cast<int32_t>(now - g_shtRetryAfterMs) >= 0);

    if (shouldPollSht) {
        r.sht20_ok = tryReadSHT20Mode(g_preferredShtMode, r.temperature, r.humidity, err);
        if (r.sht20_ok) {
            r.sht20_reg_mode = g_preferredShtMode;
        } else {
            uint8_t altMode = (g_preferredShtMode == 1) ? 2 : 1;
            if (tryReadSHT20Mode(altMode, r.temperature, r.humidity, err)) {
                r.sht20_ok = true;
                r.sht20_reg_mode = altMode;
                g_preferredShtMode = altMode;
            }
        }

        if (r.sht20_ok) {
            g_shtConsecFails = 0;
            g_shtRetryAfterMs = 0;
        } else {
            g_shtConsecFails++;
            if (g_shtConsecFails >= 2) {
                g_shtRetryAfterMs = millis() + 8000UL;
            }
        }
    }
    r.modbus_err = err;
    if (r.sht20_ok) r.sensor_status |= (1 << 0);

    // 2. OhStem Light Sensor GL5528 (Grove Analog A1 = GPIO2)
    r.light_raw = readAveragedAdc(PIN_LIGHT_ADC);
    int lightPct = map(r.light_raw, LIGHT_ADC_DARK, LIGHT_ADC_BRIGHT, 0, 100);
    r.light_pct = static_cast<uint8_t>(constrain(lightPct, 0, 100));
    r.lux = r.light_pct * 10.0f; // 0-1000 relative scale for dashboard/telemetry
    r.light_ok = true;
    r.sensor_status |= (1 << 1);

    // 3. Capacitive Soil Moisture Sensor v1.2 (Grove Analog A0 = GPIO1)
    r.soil_raw = readAveragedAdc(PIN_SOIL_MOISTURE_ADC);
    int soilPct = map(r.soil_raw, SOIL_ADC_DRY, SOIL_ADC_WET, 0, 100);
    r.soil_pct = static_cast<uint8_t>(constrain(soilPct, 0, 100));
    r.soil_ok = true;
    r.sensor_status |= (1 << 2);

    return r;
}

void printSensorReading(const SensorReading& r) {
    Serial.println("----------------------------------------------------------------");
    if (r.sht20_ok) {
        Serial.printf("[T02 SHT20 RS485] OK (mode %u) | Temp: %.1f C | Hum: %.1f %%RH\n",
                      r.sht20_reg_mode, r.temperature, r.humidity);
    } else {
        Serial.printf("[T02 SHT20 RS485] FAIL (%s) — press 'd' for Modbus diagnostic\n",
                      modbusErrorName(r.modbus_err));
    }

    Serial.printf("[ADC Light GL5528] OK         | Light: %u%% (raw=%d | ~%.0f lx)\n",
                  r.light_pct, r.light_raw, r.lux);

    Serial.printf("[ADC Soil OhStem ] OK          | Moisture: %u%% (raw=%d | cal Dry=%d Wet=%d)\n",
                  r.soil_pct, r.soil_raw, SOIL_ADC_DRY, SOIL_ADC_WET);
}
