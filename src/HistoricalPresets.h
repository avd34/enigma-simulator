#pragma once

#include <Arduino.h>
#include "ModelCatalog.h"

struct HistoricalPreset {
  MachineVersion version;
  int8_t wheels[5];
  char rings[4];
  char windows[4];
  uint8_t pairCount;
  char pairs[21];
};

uint8_t historicalPresetCount();
bool loadHistoricalPreset(uint8_t index, HistoricalPreset& preset);
const __FlashStringHelper* historicalPresetName(uint8_t index);
