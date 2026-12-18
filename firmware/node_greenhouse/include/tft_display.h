#pragma once
#include <Arduino.h>
#include "sensors.h"
#include "actuators.h"
#include "espnow_node.h"
#include "local_webserver.h"

// ==============================================================================
// Node 1 — 1.8" 128x160 SPI TFT Display (ST7735, Landscape 160x128)
// Pinout on OhStem YoloUNO:
//   SCK=D5(GPIO8), MOSI=D6(GPIO9), RST=D7(GPIO10), DC=D10(GPIO21),
//   CS=D11(GPIO38), BLK=D12(GPIO47 or 3V3)
// ==============================================================================

void initTftDisplay();
void reinitTftDisplay();
void showTftBootStatus(const char* line1, const char* line2 = nullptr);
void drawTftStaticLayout();
void updateTftDisplay(const SensorReading& reading,
                      const ActuatorState& act,
                      uint8_t mode,
                      const ControlThresholds& thresholds,
                      const EspNowStats& espnow,
                      const String& ipStr,
                      bool forceRedraw = false);
void cycleTftTabProfile();
