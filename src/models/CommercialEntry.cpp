#include "CommercialEntry.h"
#include "../BuildConfig.h"
#include <avr/pgmspace.h>

#if ENIGMA_ENABLE_SWISS_K || ENIGMA_ENABLE_RAILWAY
static const char etw[] PROGMEM = "QWERTZUIOASDFGHJKPYXCVBNML";

uint8_t commercialEntryIn(uint8_t letter) {
  for (uint8_t contact = 0; contact < 26; contact++)
    if (pgm_read_byte(&etw[contact]) == 'A' + letter) return contact;
  return letter;
}

uint8_t commercialEntryOut(uint8_t contact) { return pgm_read_byte(&etw[contact]) - 'A'; }
#endif
