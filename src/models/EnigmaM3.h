#pragma once
#include "../ModelCatalog.h"

static const ModelSpec enigmaM3Profile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3) | rollerBit(5) | rollerBit(6) |
        rollerBit(7) | rollerBit(8) | rollerBit(9),
    rollerBit(12) | rollerBit(13), 0,
    MODEL_PLUGBOARD,
    {12, -1, 1, 2, 3}, 9};
