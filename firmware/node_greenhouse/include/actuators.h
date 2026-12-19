#pragma once
#include <Arduino.h>

struct ActuatorState {
    bool     pump;
    bool     fan;
    bool     led;
    uint8_t  led_mode;         // 0=OFF, 1=ON (3-pin Relay controlling external LED Vin)
    uint32_t pump_off_at_ms;   // 0 = no timer
    uint32_t fan_off_at_ms;    // 0 = no timer
};

void initActuators();
void setPump(bool on, uint16_t duration_sec = 0);
void setFan(bool on, uint16_t duration_sec = 0);
void setGrowLed(uint8_t mode);
void beepBuzzer(uint16_t duration_ms = 250);
void allActuatorsOff();
void updateActuatorTimers();
ActuatorState getActuatorState();
