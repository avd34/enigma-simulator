#pragma once
#include "../ModelCatalog.h"

static const ModelSpec luftwaffeProfile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3) | rollerBit(5) | rollerBit(6),
    rollerBit(12) | rollerBit(13) | rollerBit(15), 0,
    MODEL_NUMERIC_WINDOWS | MODEL_UHR | MODEL_UKW_D | MODEL_PLUGBOARD,
    {12, -1, 1, 2, 3}, 9};
