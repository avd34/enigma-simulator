#pragma once
#include "../ModelCatalog.h"

static const ModelSpec enigmaM4Profile PROGMEM = {
    rollerBit(1) | rollerBit(2) | rollerBit(3) | rollerBit(5) | rollerBit(6) |
        rollerBit(7) | rollerBit(8) | rollerBit(9),
    rollerBit(4) | rollerBit(11),
    rollerBit(0) | rollerBit(10),
    MODEL_THIN_SLOT | MODEL_PLUGBOARD,
    {4, 0, 1, 2, 3}, 9};
