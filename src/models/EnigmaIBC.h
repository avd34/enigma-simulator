#pragma once
#include "../ModelCatalog.h"

static const ModelSpec enigmaIBCProfile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3) | rollerBit(5) | rollerBit(6),
    rollerBit(12) | rollerBit(13), 0,
    MODEL_NUMERIC_WINDOWS | MODEL_PLUGBOARD,
    {12, -1, 1, 2, 3}, 14};
