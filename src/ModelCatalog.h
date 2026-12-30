#pragma once

#include <Arduino.h>
#include <avr/pgmspace.h>
#include "BuildConfig.h"

enum class MachineVersion : uint8_t { M4, EnigmaIA, EnigmaIBC, M3, LuftwaffeUhr, SwissK, Railway };

enum ModelFlag : uint8_t {
  MODEL_THIN_SLOT = 1,
  MODEL_NUMERIC_WINDOWS = 2,
  MODEL_UHR = 4,
  MODEL_UKW_D = 8,
  MODEL_SWISS_K = 16,
  MODEL_RAILWAY = 32,
  MODEL_PLUGBOARD = 64
};

struct ModelSpec {
  uint16_t numberedRotors;  // Bit per roller ID.
  uint16_t reflectors;
  uint16_t thinRotors;
  uint8_t flags;
  int8_t defaults[5];      // Reflector, thin rotor, left, middle, right.
  uint8_t nameLength;       // Character count for centering the menu label.
};

constexpr uint16_t rollerBit(uint8_t id) { return (uint16_t)1U << id; }

extern MachineVersion currentVersion;
extern ModelSpec activeModel;

void activateModel(MachineVersion version);
MachineVersion defaultModel();
uint8_t compiledModelCount();
MachineVersion compiledModelAt(uint8_t index);
const __FlashStringHelper* modelName(MachineVersion version);
bool modelHas(uint8_t flag);
bool modelAllows(uint16_t mask, int8_t rollerId);
uint8_t numberedRotorCount();
