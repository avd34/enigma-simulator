#pragma once

#include "ModelCatalog.h"

struct BoxSlot {
  int16_t x, y, width, height;
  int16_t wheelWidth, wheelHeight;
  int16_t labelX, labelY;
};

bool modelBoxSlot(int8_t rollerId, BoxSlot& slot);
int8_t boxRollerAt(int16_t touchX, int16_t touchY);
