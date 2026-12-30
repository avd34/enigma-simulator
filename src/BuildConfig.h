#pragma once

// Set a model to 0 to omit it and its historical presets from this build.
// At least one model must remain enabled. The full, switchable build is the default.
#ifndef ENIGMA_ENABLE_I_A
#define ENIGMA_ENABLE_I_A 1
#endif
#ifndef ENIGMA_ENABLE_I_BC
#define ENIGMA_ENABLE_I_BC 1
#endif
#ifndef ENIGMA_ENABLE_M3
#define ENIGMA_ENABLE_M3 1
#endif
#ifndef ENIGMA_ENABLE_M4
#define ENIGMA_ENABLE_M4 1
#endif
#ifndef ENIGMA_ENABLE_LUFTWAFFE
#define ENIGMA_ENABLE_LUFTWAFFE 1
#endif
#ifndef ENIGMA_ENABLE_SWISS_K
#define ENIGMA_ENABLE_SWISS_K 1
#endif
#ifndef ENIGMA_ENABLE_RAILWAY
#define ENIGMA_ENABLE_RAILWAY 1
#endif

#define ENIGMA_MODEL_COUNT (ENIGMA_ENABLE_I_A + ENIGMA_ENABLE_I_BC + ENIGMA_ENABLE_M3 + ENIGMA_ENABLE_M4 + ENIGMA_ENABLE_LUFTWAFFE + ENIGMA_ENABLE_SWISS_K + ENIGMA_ENABLE_RAILWAY)
#define ENIGMA_PRESET_COUNT (ENIGMA_ENABLE_I_A + 2 * ENIGMA_ENABLE_I_BC + ENIGMA_ENABLE_M3 + ENIGMA_ENABLE_M4 + ENIGMA_ENABLE_RAILWAY)

#if ENIGMA_MODEL_COUNT == 0
#error Enable at least one Enigma model in BuildConfig.h
#endif
