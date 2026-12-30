#include "ModelCatalog.h"
#include <string.h>

#if ENIGMA_ENABLE_I_A
#include "models/EnigmaIA.h"
#endif
#if ENIGMA_ENABLE_I_BC
#include "models/EnigmaIBC.h"
#endif
#if ENIGMA_ENABLE_M3
#include "models/EnigmaM3.h"
#endif
#if ENIGMA_ENABLE_M4
#include "models/EnigmaM4.h"
#endif
#if ENIGMA_ENABLE_LUFTWAFFE
#include "models/Luftwaffe.h"
#endif
#if ENIGMA_ENABLE_SWISS_K
#include "models/SwissK.h"
#endif
#if ENIGMA_ENABLE_RAILWAY
#include "models/Railway.h"
#endif

static const MachineVersion compiledModels[] PROGMEM = {
#if ENIGMA_ENABLE_I_A
    MachineVersion::EnigmaIA,
#endif
#if ENIGMA_ENABLE_I_BC
    MachineVersion::EnigmaIBC,
#endif
#if ENIGMA_ENABLE_M3
    MachineVersion::M3,
#endif
#if ENIGMA_ENABLE_M4
    MachineVersion::M4,
#endif
#if ENIGMA_ENABLE_LUFTWAFFE
    MachineVersion::LuftwaffeUhr,
#endif
#if ENIGMA_ENABLE_SWISS_K
    MachineVersion::SwissK,
#endif
#if ENIGMA_ENABLE_RAILWAY
    MachineVersion::Railway,
#endif
};

MachineVersion currentVersion = MachineVersion::M4;
ModelSpec activeModel = {};

MachineVersion defaultModel() {
#if ENIGMA_ENABLE_M4
  return MachineVersion::M4;
#else
  return compiledModelAt(0);
#endif
}

uint8_t compiledModelCount() { return sizeof(compiledModels) / sizeof(compiledModels[0]); }

MachineVersion compiledModelAt(uint8_t index) {
  if (index >= compiledModelCount()) index = 0;
  return (MachineVersion)pgm_read_byte(&compiledModels[index]);
}

static bool modelIsCompiled(MachineVersion version) {
  for (uint8_t i = 0; i < compiledModelCount(); i++)
    if (compiledModelAt(i) == version) return true;
  return false;
}

void activateModel(MachineVersion version) {
  if (!modelIsCompiled(version)) version = compiledModelAt(0);
  currentVersion = version;
  switch (version) {
#if ENIGMA_ENABLE_I_A
    case MachineVersion::EnigmaIA:
      memcpy_P(&activeModel, &enigmaIAProfile, sizeof(activeModel));
      return;
#endif
#if ENIGMA_ENABLE_I_BC
    case MachineVersion::EnigmaIBC:
      memcpy_P(&activeModel, &enigmaIBCProfile, sizeof(activeModel));
      return;
#endif
#if ENIGMA_ENABLE_M3
    case MachineVersion::M3:
      memcpy_P(&activeModel, &enigmaM3Profile, sizeof(activeModel));
      return;
#endif
#if ENIGMA_ENABLE_M4
    case MachineVersion::M4:
      memcpy_P(&activeModel, &enigmaM4Profile, sizeof(activeModel));
      return;
#endif
#if ENIGMA_ENABLE_LUFTWAFFE
    case MachineVersion::LuftwaffeUhr:
      memcpy_P(&activeModel, &luftwaffeProfile, sizeof(activeModel));
      return;
#endif
#if ENIGMA_ENABLE_SWISS_K
    case MachineVersion::SwissK:
      memcpy_P(&activeModel, &swissKProfile, sizeof(activeModel));
      return;
#endif
#if ENIGMA_ENABLE_RAILWAY
    case MachineVersion::Railway:
      memcpy_P(&activeModel, &railwayProfile, sizeof(activeModel));
      return;
#endif
  }
}

const __FlashStringHelper* modelName(MachineVersion version) {
  switch (version) {
#if ENIGMA_ENABLE_I_A
    case MachineVersion::EnigmaIA: return F("ENIGMA I (A)");
#endif
#if ENIGMA_ENABLE_I_BC
    case MachineVersion::EnigmaIBC: return F("ENIGMA I (B/C)");
#endif
#if ENIGMA_ENABLE_M3
    case MachineVersion::M3: return F("ENIGMA M3");
#endif
#if ENIGMA_ENABLE_M4
    case MachineVersion::M4: return F("ENIGMA M4");
#endif
#if ENIGMA_ENABLE_LUFTWAFFE
    case MachineVersion::LuftwaffeUhr: return F("LUFTWAFFE");
#endif
#if ENIGMA_ENABLE_SWISS_K
    case MachineVersion::SwissK: return F("SWISS K");
#endif
#if ENIGMA_ENABLE_RAILWAY
    case MachineVersion::Railway: return F("ROCKET I");
#endif
  }
  return F("");
}

bool modelHas(uint8_t flag) { return (activeModel.flags & flag) != 0; }

bool modelAllows(uint16_t mask, int8_t rollerId) {
  return rollerId >= 0 && rollerId < 16 && (mask & rollerBit(rollerId));
}

uint8_t numberedRotorCount() {
  uint8_t count = 0;
  for (uint8_t id = 1; id <= 9; id++)
    if (modelAllows(activeModel.numberedRotors, id)) count++;
  return count;
}
