#pragma once
#include "../ModelCatalog.h"

// Swiss Air Force K: known Swiss rewiring, standard Enigma stepping.
// ID 14 is the settable Swiss UKW only while this model is active.
static const ModelSpec swissKProfile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3),
    rollerBit(14), 0,
    MODEL_SWISS_K,
    {14, -1, 1, 2, 3}, 7};
