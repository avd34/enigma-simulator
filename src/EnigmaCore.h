#pragma once

#include <Arduino.h>
#include "ModelCatalog.h"

constexpr uint8_t NUM_KEYS = 26;
constexpr uint8_t MAX_PLUG_PAIRS = NUM_KEYS / 2;
constexpr int8_t WIDE_B_ID = 12;
constexpr int8_t WIDE_C_ID = 13;
constexpr int8_t WIDE_A_ID = 14;
constexpr int8_t WIDE_D_ID = 15;

struct MachineState {
  int8_t wheels[5];          // Reflector, optional thin wheel, three moving wheels.
  char positions[4];         // Thin wheel, left, middle, right.
  char reflectorPosition;    // Settable Swiss K UKW; A for other models.
  uint8_t reflectorRing;     // Ring offset for settable commercial UKWs.
  uint8_t rings[10];         // Ring setting for Beta, I-VIII, Gamma.
  char parkedLetters[10];    // Saved window letter when a wheel is removed.
  uint8_t pairs[MAX_PLUG_PAIRS][2];
  uint8_t pairCount;
  uint8_t uhrSetting;
  bool uhrEnabled;
  char ukwDPartner[27];
};

extern MachineState machine;

void resetModelSetup();
int8_t ringIndexForRoller(int8_t rollerId);
int8_t machineSlotForRoller(int8_t rollerId);
bool machineComplete();
bool rollerFitsSlot(int8_t rollerId, int8_t slot);
bool removeRoller(int8_t rollerId);
bool installRoller(int8_t rollerId, int8_t slot);
bool turnRotor(int rotorIndex, int direction);
bool turnReflector(int direction);
uint8_t advanceRotors();   // Bit i is set when visible wheel i advanced.
char encipherLetter(char input);
