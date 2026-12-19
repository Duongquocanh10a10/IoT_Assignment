#pragma once
#include <Arduino.h>
#include "sensors.h"

struct ControlThresholds {
    float   temp_high_c;
    uint8_t soil_low_pct;
    uint8_t light_low_pct;
};

using StateChangedCallback = void (*)();

void initLocalWebserver(
    const SensorReading* latestReadingPtr,
    uint8_t* modePtr,
    ControlThresholds* thresholdsPtr,
    StateChangedCallback onControlChanged
);

void handleLocalWebserver();
