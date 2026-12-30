#include "SwissKWiring.h"
#include "../BuildConfig.h"
#include <avr/pgmspace.h>

#if ENIGMA_ENABLE_SWISS_K
// Swiss Air Force wiring documented by Weierud and Hamer. The earlier
// enigmamuseum transcription has two duplicate letters; the corrected
// permutation and involutive UKW are used here.
static const char rotors[3][27] PROGMEM = {
    "PEZUOHXSCVFMTBGLRINQJWAYDK",
    "ZOUESYDKFWPCIQXHMVBLGNJRAT",
    "EHRVXGAOBQUSIMZFLYNWKTPDJC"};
static const char ukw[] PROGMEM = "IMETCGFRAYSQBZXWLHKDVUPOJN";

static uint8_t wrap26(int16_t value) {
  while (value < 0) value += 26;
  while (value >= 26) value -= 26;
  return (uint8_t)value;
}

bool swissAtTurnover(int8_t id, char window) {
  return (id == 1 && window == 'Y') ||
         (id == 2 && window == 'E') ||
         (id == 3 && window == 'N');
}

uint8_t swissRotorContact(uint8_t contact, int8_t id, int16_t shift, bool reverse) {
  uint8_t input = wrap26(contact + shift);
  uint8_t index = id - 1;
  if (!reverse) return wrap26((int16_t)pgm_read_byte(&rotors[index][input]) - 'A' - shift);
  for (uint8_t i = 0; i < 26; i++)
    if (pgm_read_byte(&rotors[index][i]) == 'A' + input) return wrap26((int16_t)i - shift);
  return contact;
}

uint8_t swissReflect(uint8_t contact, char position, uint8_t ring) {
  int16_t shift = position - 'A' - ring;
  return wrap26((int16_t)pgm_read_byte(&ukw[wrap26(contact + shift)]) - 'A' - shift);
}
#endif
