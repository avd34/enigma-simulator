#pragma once
#include "../ModelCatalog.h"

static const ModelSpec enigmaIAProfile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3),
    rollerBit(14), 0,
    MODEL_NUMERIC_WINDOWS | MODEL_PLUGBOARD,
    {14, -1, 1, 2, 3}, 12};
