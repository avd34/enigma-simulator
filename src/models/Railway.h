#pragma once
#include "../ModelCatalog.h"

// Rocket I with Bletchley Park's recovered wheel numbering and wiring.
// ID 14 is the settable Railway UKW while this model is active.
static const ModelSpec railwayProfile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3),
    rollerBit(14), 0,
    MODEL_RAILWAY,
    {14, -1, 1, 2, 3}, 8};
