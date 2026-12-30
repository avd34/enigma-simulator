#include "ModelLayout.h"
#include "EnigmaCore.h"

bool modelBoxSlot(int8_t id, BoxSlot& slot) {
  if (modelAllows(activeModel.numberedRotors, id)) {
    uint8_t count = numberedRotorCount();
    uint8_t index = id <= 3 ? id - 1 : id - 2;
    slot.x = (count == 3 ? 78 : count == 5 ? 42 : 15) +
             index * (count == 8 ? 27 : 36);
    slot.y = 226;
    slot.width = 20;
    slot.height = 27;
    slot.wheelWidth = 14;
    slot.wheelHeight = 23;
    slot.labelX = slot.x + 10;
    slot.labelY = 216;
    return true;
  }
  if (modelHas(MODEL_THIN_SLOT)) {
    int8_t index = id == 0 ? 0 : id == 10 ? 1 : id == 4 ? 2 : id == 11 ? 3 : -1;
    if (index < 0 || (index < 2 ? !modelAllows(activeModel.thinRotors, id)
                                 : !modelAllows(activeModel.reflectors, id))) return false;
    int16_t center = 40 + index * 53;
    slot.x = center - 7;
    slot.y = 277;
    slot.width = 14;
    slot.height = 27;
    slot.wheelWidth = 8;
    slot.wheelHeight = index < 2 ? 23 : 17;
    slot.labelX = center - (index == 0 ? 12 : index == 3 ? 18 : 15);
    slot.labelY = 266;
    return true;
  }
  if (!modelAllows(activeModel.reflectors, id)) return false;
  int16_t center = id == WIDE_A_ID ? 120 : id == WIDE_B_ID ? 90 :
                   id == WIDE_C_ID ? 150 : 210;
  slot.x = center - 8;
  slot.y = 277;
  slot.width = 16;
  slot.height = 27;
  slot.wheelWidth = 10;
  slot.wheelHeight = 23;
  slot.labelX = center - 15;
  slot.labelY = 266;
  return true;
}

int8_t boxRollerAt(int16_t touchX, int16_t touchY) {
  BoxSlot slot;
  for (int8_t id = 0; id < 16; id++) {
    if (!modelBoxSlot(id, slot)) continue;
    if (id == 0 || id == 4 || id == 10 || id == 11) {
      // The narrow M4 slots have a wider touch target.
      if (touchX >= slot.x - 4 && touchX < slot.x + slot.width + 4 &&
          touchY >= slot.y - 4 && touchY < slot.y + slot.height + 4) return id;
    } else if (id >= WIDE_B_ID) {
      if (touchX >= slot.x && touchX < slot.x + slot.width &&
          touchY >= slot.y - 4 && touchY < slot.y + slot.height + 4) return id;
    } else if (touchX >= slot.x && touchX < slot.x + slot.width &&
               touchY >= slot.y && touchY < slot.y + slot.height) return id;
  }
  return -1;
}
