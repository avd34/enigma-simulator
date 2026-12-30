#include "HistoricalPresets.h"
#include "EnigmaCore.h"
#include <avr/pgmspace.h>
#include <string.h>

#if ENIGMA_PRESET_COUNT > 0
static const HistoricalPreset presets[] PROGMEM = {
#if ENIGMA_ENABLE_I_A
    // 1930 instruction-manual test: https://cryptocellar.org/enigma/e-message-1930.html
    {MachineVersion::EnigmaIA, {WIDE_A_ID, -1, 2, 1, 3},
     {'A', 'X', 'M', 'V'}, {'A', 'A', 'B', 'L'}, 6, "AMFINVPSTUWZ"},
#endif
#if ENIGMA_ENABLE_I_BC
    // 7 July 1941, two parts with different message starts:
    // https://cryptocellar.org/bgac/heeresgruppe-nord-july-1941.pdf
    {MachineVersion::EnigmaIBC, {WIDE_B_ID, -1, 2, 5, 6},
     {'A', 'B', 'U', 'L'}, {'A', 'B', 'L', 'A'}, 10, "AVBSCGDLFUHZINKMOWRX"},
    {MachineVersion::EnigmaIBC, {WIDE_B_ID, -1, 2, 5, 6},
     {'A', 'B', 'U', 'L'}, {'A', 'L', 'S', 'D'}, 10, "AVBSCGDLFUHZINKMOWRX"},
#endif
#if ENIGMA_ENABLE_M4
    // U-264, 19 November 1942: https://www.equn.com/m4/m4-project-first-break.html
    {MachineVersion::M4, {4, 0, 2, 5, 1},
     {'A', 'A', 'A', 'V'}, {'V', 'J', 'N', 'A'}, 10, "ATBLDFGJHMNWOPQYRZVX"},
#endif
#if ENIGMA_ENABLE_M3
    // Scharnhorst, 26 December 1943: https://www.cryptocellar.org/bgac/scharnhorst.html
    {MachineVersion::M3, {WIDE_B_ID, -1, 3, 7, 9},
     {'A', 'A', 'H', 'M'}, {'A', 'U', 'Z', 'V'}, 10, "ANEZHKIJLRMQOTPVSWUX"},
#endif
#if ENIGMA_ENABLE_RAILWAY
    // Reconstructed Railway message from Turing's wartime demonstration.
    // Ring and window arrays include the settable UKW in their first element.
    {MachineVersion::Railway, {WIDE_A_ID, -1, 3, 1, 2},
     {'Z', 'Q', 'P', 'M'}, {'J', 'E', 'Z', 'A'}, 0, ""},
#endif
};
static_assert(sizeof(presets) / sizeof(presets[0]) == ENIGMA_PRESET_COUNT,
              "Preset count does not match enabled models");
#endif

uint8_t historicalPresetCount() { return ENIGMA_PRESET_COUNT; }

bool loadHistoricalPreset(uint8_t index, HistoricalPreset& preset) {
#if ENIGMA_PRESET_COUNT > 0
  if (index >= historicalPresetCount()) return false;
  memcpy_P(&preset, &presets[index], sizeof(preset));
  return true;
#else
  (void)index;
  (void)preset;
  return false;
#endif
}

const __FlashStringHelper* historicalPresetName(uint8_t index) {
  uint8_t row = 0;
#if ENIGMA_ENABLE_I_A
  if (index == row++) return F("1930 ENIGMA MANUAL TEST");
#endif
#if ENIGMA_ENABLE_I_BC
  if (index == row++) return F("07 JUL 1941 BARBAROSSA 20/1");
  if (index == row++) return F("07 JUL 1941 BARBAROSSA 20/2");
#endif
#if ENIGMA_ENABLE_M4
  if (index == row++) return F("19 NOV 1942 U-264");
#endif
#if ENIGMA_ENABLE_M3
  if (index == row++) return F("26 DEC 1943 SCHARNHORST");
#endif
#if ENIGMA_ENABLE_RAILWAY
  if (index == row++) return F("1940 TURING RAILWAY TEST");
#endif
  return F("");
}
