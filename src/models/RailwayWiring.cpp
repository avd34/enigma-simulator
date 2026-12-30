#include "RailwayWiring.h"
#include "../BuildConfig.h"
#include <avr/pgmspace.h>

#if ENIGMA_ENABLE_RAILWAY
// Hamer, Sullivan and Weierud, Enigma Variations, Figure 1.
// These are BP recovered wheel labels; they differ from the labels on K438.
static const char rotors[3][27] PROGMEM = {
    "JGDQOXUSCAMIFRVTPNEWKBLZYH",
    "NTZPSFBOKMWRCJDIVLAEYUXHGQ",
    "JVIUBHTCDYAKEQZPOSGXNRMWFL"};
static const char ukw[] PROGMEM = "QYHOGNECVPUZTFDJAXWMKISRBL";

static uint8_t wrap26(int16_t value) {
  if (value < 0) value += 26;
  if (value >= 26) value -= 26;
  return (uint8_t)value;
}

bool railwayAtTurnover(int8_t id, char window) {
  return (id == 1 && window == 'N') ||
         (id == 2 && window == 'E') ||
         (id == 3 && window == 'Y');
}

uint8_t railwayRotorContact(uint8_t contact, int8_t id, int16_t shift, bool reverse) {
  uint8_t input = wrap26(contact + shift);
  uint8_t index = id - 1;
  if (!reverse) return wrap26((int16_t)pgm_read_byte(&rotors[index][input]) - 'A' - shift);
  for (uint8_t i = 0; i < 26; i++)
    if (pgm_read_byte(&rotors[index][i]) == 'A' + input) return wrap26((int16_t)i - shift);
  return contact;
}

uint8_t railwayReflect(uint8_t contact, char position, uint8_t ring) {
  int16_t shift = position - 'A' - ring;
  return wrap26((int16_t)pgm_read_byte(&ukw[wrap26(contact + shift)]) - 'A' - shift);
}
#endif
