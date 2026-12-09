#include "sensors.h"
#include <Wire.h>
#include <BH1750.h>
#include <ModbusMaster.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

static HardwareSerial RS485Serial(1);
static ModbusMaster sht20Node;
static BH1750 lightMeter;
static bool g_bh1750Ready = false;
static uint8_t g_preferredShtMode = 0; // 0=auto-detect, 1=FC04@0x0001, 2=FC03@0x0000

#if PIN_RS485_DE_RE >= 0
static void preTransmission() {
    digitalWrite(PIN_RS485_DE_RE, HIGH);
    delayMicroseconds(50);
}
static void postTransmission() {
    RS485Serial.flush();
    delayMicroseconds(50);
    digitalWrite(PIN_RS485_DE_RE, LOW);
}
#endif

static const char* modbusErrorName(uint8_t code) {
    switch (code) {
        case ModbusMaster::ku8MBSuccess:               return "OK";
        case ModbusMaster::ku8MBIllegalFunction:       return "IllegalFunction(0x01)";
        case ModbusMaster::ku8MBIllegalDataAddress:    return "IllegalDataAddress(0x02)";
        case ModbusMaster::ku8MBIllegalDataValue:      return "IllegalDataValue(0x03)";
        case ModbusMaster::ku8MBSlaveDeviceFailure:    return "SlaveDeviceFailure(0x04)";
        case ModbusMaster::ku8MBInvalidSlaveID:        return "InvalidSlaveID(0xE0)";
        case ModbusMaster::ku8MBInvalidFunction:       return "InvalidFunction(0xE1)";
        case ModbusMaster::ku8MBResponseTimedOut:      return "ResponseTimedOut(0xE2)";
        case ModbusMaster::ku8MBInvalidCRC:            return "InvalidCRC(0xE3)";
        default:                                       return "UnknownError";
    }
}

void initSensors() {
    // 1. RS485 UART1 for industrial SHT20 Modbus RTU (T02)
    RS485Serial.begin(SHT20_MODBUS_BAUDRATE, SERIAL_8N1, PIN_RS485_RX, PIN_RS485_TX);
    sht20Node.begin(SHT20_MODBUS_SLAVE_ID, RS485Serial);

#if PIN_RS485_DE_RE >= 0
    pinMode(PIN_RS485_DE_RE, OUTPUT);
    digitalWrite(PIN_RS485_DE_RE, LOW);
    sht20Node.preTransmission(preTransmission);
    sht20Node.postTransmission(postTransmission);
#endif

    // 2. I2C bus for BH1750 (+ optional OLED)
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(100000);
    g_bh1750Ready = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire);
    if (!g_bh1750Ready) {
        // Retry alternate address 0x5C (ADDR pin HIGH)
        g_bh1750Ready = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x5C, &Wire);
    }

    // 3. Capacitive Soil Moisture ADC (12-bit, 0-3.3V full scale)
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_SOIL_MOISTURE_ADC, ADC_11db);
    pinMode(PIN_SOIL_MOISTURE_ADC, INPUT);

    Serial.printf("[Sensors] RS485 UART1 RX=GPIO%d TX=GPIO%d @ %d bps (Slave %d)\n",
                  PIN_RS485_RX, PIN_RS485_TX, SHT20_MODBUS_BAUDRATE, SHT20_MODBUS_SLAVE_ID);
    Serial.printf("[Sensors] I2C SDA=GPIO%d SCL=GPIO%d | BH1750=%s\n",
                  PIN_I2C_SDA, PIN_I2C_SCL, g_bh1750Ready ? "OK" : "NOT FOUND");
    Serial.printf("[Sensors] Soil Moisture ADC=GPIO%d (Dry=%d, Wet=%d)\n",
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
            if (addr == 0x23 || addr == 0x5C) Serial.print(" (BH1750 Light Sensor)");
            else if (addr == 0x3C || addr == 0x3D) Serial.print(" (OLED SSD1306)");
            else if (addr == 0x38) Serial.print(" (AHT20/DHT20)");
            Serial.println();
            found++;
        }
    }
    if (found == 0) {
        Serial.println("  -> No I2C devices found (check SDA/SCL pins & 3.3V power).");
    } else if (!g_bh1750Ready) {
        g_bh1750Ready = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire) ||
                        lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x5C, &Wire);
    }
}

static bool tryReadSHT20Mode(uint8_t mode, float& temp, float& hum, uint8_t& errOut) {
    // Flush any leftover bytes before issuing Modbus query
    while (RS485Serial.available()) RS485Serial.read();

    uint8_t res;
    if (mode == 1) {
        // Standard XY-MD02 / SHT20 RS485: FC 0x04 Input Registers 0x0001 (Temp), 0x0002 (Hum)
        res = sht20Node.readInputRegisters(0x0001, 2);
    } else {
        // Alternate SHT20 RS485 firmware: FC 0x03 Holding Registers 0x0000 (Hum/Temp)
        res = sht20Node.readHoldingRegisters(0x0000, 2);
    }
    errOut = res;
    if (res != ModbusMaster::ku8MBSuccess) {
        return false;
    }

    int16_t r0 = static_cast<int16_t>(sht20Node.getResponseBuffer(0));
    uint16_t r1 = sht20Node.getResponseBuffer(1);

    float t, h;
    if (mode == 1) {
        t = r0 / 10.0f;
        h = r1 / 10.0f;
    } else {
        // Some FC03 SHT20 sensors put Humidity at 0x0000 and Temp at 0x0001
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
    Serial.println("\n[SHT20 Modbus Diagnostic] Testing register layouts on Slave ID " + String(SHT20_MODBUS_SLAVE_ID) + "...");

    struct Probe { const char* name; bool isInput; uint16_t reg; };
    const Probe probes[] = {
        {"FC04 InputRegs @ 0x0001 (XY-MD02 standard)", true,  0x0001},
        {"FC04 InputRegs @ 0x0000",                    true,  0x0000},
        {"FC03 HoldRegs  @ 0x0000",                    false, 0x0000},
        {"FC03 HoldRegs  @ 0x0001",                    false, 0x0001},
    };

    for (const auto& p : probes) {
        while (RS485Serial.available()) RS485Serial.read();
        uint8_t res = p.isInput
            ? sht20Node.readInputRegisters(p.reg, 2)
            : sht20Node.readHoldingRegisters(p.reg, 2);

        Serial.printf("  %-44s -> %s", p.name, modbusErrorName(res));
        if (res == ModbusMaster::ku8MBSuccess) {
            uint16_t v0 = sht20Node.getResponseBuffer(0);
            uint16_t v1 = sht20Node.getResponseBuffer(1);
            Serial.printf(" | raw0=%u (%.1f), raw1=%u (%.1f)", v0, (int16_t)v0 / 10.0f, v1, v1 / 10.0f);
        }
        Serial.println();
        delay(120);
    }
    Serial.println("  Tip: If all return ResponseTimedOut(0xE2): check SHT20 5V power, common GND, swap A+/B-, or swap RX/TX.");
}

SensorReading readAllSensors() {
    SensorReading r{};

    // 1. SHT20 Modbus RS485 (T02)
    uint8_t err = 0;
    if (g_preferredShtMode != 0) {
        r.sht20_ok = tryReadSHT20Mode(g_preferredShtMode, r.temperature, r.humidity, err);
        if (r.sht20_ok) r.sht20_reg_mode = g_preferredShtMode;
    }
    if (!r.sht20_ok) {
        if (tryReadSHT20Mode(1, r.temperature, r.humidity, err)) {
            r.sht20_ok = true;
            r.sht20_reg_mode = 1;
            g_preferredShtMode = 1;
        } else {
            delay(80);
            if (tryReadSHT20Mode(2, r.temperature, r.humidity, err)) {
                r.sht20_ok = true;
                r.sht20_reg_mode = 2;
                g_preferredShtMode = 2;
            }
        }
    }
    r.modbus_err = err;
    if (r.sht20_ok) r.sensor_status |= (1 << 0);

    // 2. BH1750 Light Sensor (I2C) — only read if detected at boot (avoids I2C error spam when unplugged)
    if (g_bh1750Ready) {
        float lx = lightMeter.readLightLevel();
        if (lx >= 0.0f) {
            r.bh1750_ok = true;
            r.lux = lx;
            r.sensor_status |= (1 << 1);
        }
    }

    // 3. Capacitive Soil Moisture Sensor (10-sample average)
    long sum = 0;
    for (int i = 0; i < 10; i++) {
        sum += analogRead(PIN_SOIL_MOISTURE_ADC);
        delay(2);
    }
    r.soil_raw = static_cast<int>(sum / 10);
    int pct = map(r.soil_raw, SOIL_ADC_DRY, SOIL_ADC_WET, 0, 100);
    r.soil_pct = static_cast<uint8_t>(constrain(pct, 0, 100));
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

    if (r.bh1750_ok) {
        Serial.printf("[I2C BH1750     ] OK          | Light: %.1f lx\n", r.lux);
    } else {
        Serial.println("[I2C BH1750     ] NOT FOUND   — press 'i' for I2C scan");
    }

    Serial.printf("[ADC Soil v1.2  ] OK          | Moisture: %u%% (raw=%d | cal Dry=%d Wet=%d)\n",
                  r.soil_pct, r.soil_raw, SOIL_ADC_DRY, SOIL_ADC_WET);
}
