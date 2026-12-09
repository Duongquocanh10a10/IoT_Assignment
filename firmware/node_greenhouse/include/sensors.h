#pragma once
#include <Arduino.h>

struct SensorReading {
    bool     sht20_ok;
    float    temperature;      // Celsius
    float    humidity;         // %RH
    uint8_t  sht20_reg_mode;   // 1 = FC04@0x0001, 2 = FC03@0x0000, 0 = failed
    uint8_t  modbus_err;       // Last ModbusMaster result code (0 = success)

    bool     light_ok;
    int      light_raw;        // 12-bit ADC raw from OhStem GL5528 (0-4095)
    uint8_t  light_pct;        // Calibrated 0-100%
    float    lux;              // Estimated relative Lux (0-1000) for telemetry compatibility

    bool     soil_ok;
    int      soil_raw;         // 12-bit ADC raw (0-4095)
    uint8_t  soil_pct;         // Calibrated 0-100%

    uint8_t  sensor_status;    // Bitmask: bit0=SHT20, bit1=LIGHT(GL5528), bit2=SOIL
};

void initSensors();
void scanI2CBus();
void scanAdcPins();
void runSHT20Diagnostic();
SensorReading readAllSensors();
void printSensorReading(const SensorReading& r);
