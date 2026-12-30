#include "EnigmaCore.h"
#include <avr/pgmspace.h>
#include <string.h>
#if ENIGMA_ENABLE_SWISS_K
#include "models/SwissKWiring.h"
#endif
#if ENIGMA_ENABLE_RAILWAY
#include "models/RailwayWiring.h"
#endif
#if ENIGMA_ENABLE_SWISS_K || ENIGMA_ENABLE_RAILWAY
#include "models/CommercialEntry.h"
#endif

MachineState machine = {
    {4, 0, 1, 2, 3}, {'A', 'A', 'A', 'A'}, 'A', 0, {0},
    {'A', 'A', 'A', 'A', 'A', 'A', 'A', 'A', 'A', 'A'},
    {{0}}, 0, 0, false, "VOTMZNXQSYRUDFBWHKICLAPGJE"};

void resetModelSetup() {
  for (uint8_t slot = 0; slot < 5; slot++) machine.wheels[slot] = activeModel.defaults[slot];
  for (uint8_t i = 0; i < 4; i++) machine.positions[i] = 'A';
  machine.reflectorPosition = 'A';
  machine.reflectorRing = 0;
  for (uint8_t i = 0; i < 10; i++) {
    machine.rings[i] = 0;
    machine.parkedLetters[i] = 'A';
  }
  machine.uhrSetting = 0;
  machine.uhrEnabled = false;
}

// Red/white contact wiring, white contact index -> red contact index.
// https://www.cryptomuseum.com/crypto/enigma/uhr/index.htm
// https://de.wikipedia.org/wiki/Enigma-Uhr#Funktion
const uint8_t uhrWiring[40] PROGMEM = {26, 11, 24, 21, 2,  31, 0,  25, 30, 39, 28, 13, 22, 35,
                                       20, 37, 6,  23, 4,  33, 34, 19, 32, 9,  18, 7,  16, 17,
                                       10, 3,  8,  1,  38, 27, 36, 29, 14, 15, 12, 5};

// Order of the black (b) leads around the static contact ring.
const uint8_t uhrBlackLeadOrder[10] PROGMEM = {7, 1, 8, 6, 2, 9, 5, 3, 10, 4};

// Beta, I-VIII, Gamma. Historical right-to-left wirings, stored in flash.
// Source: https://enigmamuseum.com/rotwirg.htm
const char rotorWirings[10][27] PROGMEM = {
    "LEYJVCNIXWPBQMDRTAKZGFUHOS",  // Beta
    "EKMFLGDQVZNTOWYHXUSPAIBRCJ",  // I
    "AJDKSIRUXBLHWTMCQGZNPYFVOE",  // II
    "BDFHJLCPRTXVZNYEIWGAKMUSQO",  // III
    "ESOVPZJAYQUIRHXLNFTGKDCMWB",  // IV
    "VZBRGITYUPSDNHLXAWMJQOFECK",  // V
    "JPGVOUMFYQBENHZRDKASXLICTW",  // VI
    "NZJHGRCXMYSWBOUFAIVLPEKQDT",  // VII
    "FKQHTLXOCBJSPDZRAMEWNIUYGV",  // VIII
    "FSOKANUERHMBTIYCWLQPZXVGJD"   // Gamma
};
const char thinReflectorWirings[2][27] PROGMEM = {
    "ENKQAUYWJICOPBLMDXZVFTHRGS",  // Bruno / thin B
    "RDOBJNTKVEHMLFCWZAXGYIPSUQ"   // Caesar / thin C
};
const char wideReflectorWirings[3][27] PROGMEM = {
    "YRUHQSLDPXNGOKMIEBFZCWVJAT",  // UKW B, Enigma I
    "FVPJIAOYEDRZXWGCTKUQSBNMHL",  // UKW C, Enigma I
    "EJMZALYXVBWFCRQUONTSPIKHGD"   // UKW A, early Enigma I
};
// UKW-D sockets are labelled as on Luftwaffe key sheets. The omitted J/Y
// sockets are permanently joined; in normal rotor contact order they are B/O.
// Source: Ostwald & Weierud, History and Modern Cryptanalysis of Enigma's
// Pluggable Reflector, pp. 9-10 (Cryptomuseum postprint).
const char ukwDContactOrder[] PROGMEM = "AZYXWVUTSORQPNMLKJIHGFEDBC";

// Initial 12 adjustable pairs are from the recovered 11 March 1945 key.
// Each entry is the German-labelled partner; J/Y remain fixed.

// Machine slots: reflector, optional M4 thin rotor, and three moving rotors.
// Roller IDs match the box and splash-screen IDs.

int8_t machineSlotForRoller(int8_t rollerId) {
  for (int8_t slot = 0; slot < 5; slot++) {
    if (machine.wheels[slot] == rollerId) return slot;
  }
  return -1;
}

bool machineComplete() {
  if (modelHas(MODEL_UHR) && machine.uhrEnabled && machine.pairCount != 10)
    return false;
  for (int8_t slot = 0; slot < 5; slot++) {
    if (slot == 1 && !modelHas(MODEL_THIN_SLOT)) continue;
    if (machine.wheels[slot] < 0) return false;
  }
  return true;
}

bool rollerFitsSlot(int8_t rollerId, int8_t slot) {
  if (slot == 0) return modelAllows(activeModel.reflectors, rollerId);
  if (slot == 1) return modelAllows(activeModel.thinRotors, rollerId);
  return slot >= 2 && slot <= 4 && modelAllows(activeModel.numberedRotors, rollerId);
}

bool removeRoller(int8_t rollerId) {
  int8_t slot = machineSlotForRoller(rollerId);
  if (slot < 0) return false;
  if (slot > 0) machine.parkedLetters[ringIndexForRoller(rollerId)] = machine.positions[slot - 1];
  machine.wheels[slot] = -1;
  return true;
}

bool installRoller(int8_t rollerId, int8_t slot) {
  if (slot < 0 || slot > 4 || machine.wheels[slot] >= 0 || machineSlotForRoller(rollerId) >= 0 ||
      !rollerFitsSlot(rollerId, slot))
    return false;
  machine.wheels[slot] = rollerId;
  if (slot > 0) machine.positions[slot - 1] = machine.parkedLetters[ringIndexForRoller(rollerId)];
  return true;
}

bool rotorAtTurnover(int8_t rollerId, char letter) {
#if ENIGMA_ENABLE_SWISS_K
  if (modelHas(MODEL_SWISS_K)) return swissAtTurnover(rollerId, letter);
#endif
#if ENIGMA_ENABLE_RAILWAY
  if (modelHas(MODEL_RAILWAY)) return railwayAtTurnover(rollerId, letter);
#endif
  switch (rollerId) {
    case 1:
      return letter == 'Q';
    case 2:
      return letter == 'E';
    case 3:
      return letter == 'V';
    case 5:
      return letter == 'J';
    case 6:
      return letter == 'Z';
    case 7:
    case 8:
    case 9:
      return letter == 'Z' || letter == 'M';
    default:
      return false;
  }
}

uint8_t wrap26(int16_t value) {
  if (value < 0) value += 26;
  if (value >= 26) value -= 26;
  return (uint8_t)value;
}

uint8_t plugboardSwap(uint8_t contact) {
  // A cable crosses the two socket contacts in both directions. An empty
  // socket's shorting bar leaves its letter unchanged (01=A through 26=Z).
  for (uint8_t i = 0; i < machine.pairCount; i++) {
    if (machine.pairs[i][0] == contact) return machine.pairs[i][1];
    if (machine.pairs[i][1] == contact) return machine.pairs[i][0];
  }
  return contact;
}

uint8_t uhrSwap(uint8_t contact, bool reverse) {
  if (machine.pairCount != 10) return contact;
  // Each pair's first socket receives the red a lead, its second the black b.
  // The entry path uses the thick contacts; the return path uses the thin ones.
  for (uint8_t pair = 0; pair < 10; pair++) {
    uint8_t pinOffset = reverse ? 2 : 0;
    if (contact == machine.pairs[pair][0]) {
      uint8_t red = (4 * pair + pinOffset + machine.uhrSetting) % 40;
      uint8_t white = 0;
      while (pgm_read_byte(&uhrWiring[white]) != red) white++;
      uint8_t position = ((white + 40 - machine.uhrSetting) % 40) / 4;
      uint8_t blackPair = pgm_read_byte(&uhrBlackLeadOrder[position]) - 1;
      return machine.pairs[blackPair][1];
    }
    if (contact == machine.pairs[pair][1]) {
      uint8_t position = 0;
      while (pgm_read_byte(&uhrBlackLeadOrder[position]) != pair + 1) position++;
      uint8_t white = (4 * position + pinOffset + machine.uhrSetting) % 40;
      uint8_t red = pgm_read_byte(&uhrWiring[white]);
      uint8_t redPair = ((red + 40 - machine.uhrSetting) % 40) / 4;
      return machine.pairs[redPair][0];
    }
  }
  return contact;  // Six sockets have no Uhr leads.
}

uint8_t rotorContact(uint8_t contact, uint8_t slot, bool reverse) {
  int8_t wiringIndex = ringIndexForRoller(machine.wheels[slot]);
  int16_t shift = (machine.positions[slot - 1] - 'A') - machine.rings[wiringIndex];
  uint8_t shifted = wrap26(contact + shift);
#if ENIGMA_ENABLE_SWISS_K
  if (modelHas(MODEL_SWISS_K))
    return swissRotorContact(contact, machine.wheels[slot], shift, reverse);
#endif
#if ENIGMA_ENABLE_RAILWAY
  if (modelHas(MODEL_RAILWAY))
    return railwayRotorContact(contact, machine.wheels[slot], shift, reverse);
#endif
  if (!reverse) {
    uint8_t wired = pgm_read_byte(&rotorWirings[wiringIndex][shifted]) - 'A';
    return wrap26((int16_t)wired - shift);
  }
  char target = 'A' + shifted;
  for (uint8_t i = 0; i < 26; i++) {
    if (pgm_read_byte(&rotorWirings[wiringIndex][i]) == target) {
      return wrap26((int16_t)i - shift);
    }
  }
  return contact;
}

uint8_t ukwDContact(uint8_t contact) {
  // Convert the usual A-Z rotor contact to the German-labelled UKW-D socket,
  // follow its internal jumper, then convert back to rotor contact order.
  for (uint8_t socket = 0; socket < 26; socket++) {
    if (pgm_read_byte(&ukwDContactOrder[socket]) == 'A' + contact)
      return pgm_read_byte(&ukwDContactOrder[machine.ukwDPartner[socket] - 'A']) - 'A';
  }
  return contact;
}

char encipherLetter(char input) {
  bool useUhr = modelHas(MODEL_UHR) && machine.uhrEnabled;
  uint8_t contact = input - 'A';
  if (modelHas(MODEL_PLUGBOARD))
    contact = useUhr ? uhrSwap(contact, false) : plugboardSwap(contact);
#if ENIGMA_ENABLE_SWISS_K || ENIGMA_ENABLE_RAILWAY
  if (modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY))
    contact = commercialEntryIn(contact);
#endif
  // The three moving rotors are shared; only M4 adds Beta/Gamma before UKW.
  uint8_t firstSlot = modelHas(MODEL_THIN_SLOT) ? 1 : 2;
  for (int8_t slot = 4; slot >= firstSlot; slot--) contact = rotorContact(contact, slot, false);
  if (modelHas(MODEL_THIN_SLOT)) {
    uint8_t reflector = machine.wheels[0] == 4 ? 0 : 1;
    contact = pgm_read_byte(&thinReflectorWirings[reflector][contact]) - 'A';
  } else {
    if (modelHas(MODEL_SWISS_K)) {
#if ENIGMA_ENABLE_SWISS_K
      contact = swissReflect(contact, machine.reflectorPosition, machine.reflectorRing);
#endif
    } else if (modelHas(MODEL_RAILWAY)) {
#if ENIGMA_ENABLE_RAILWAY
      contact = railwayReflect(contact, machine.reflectorPosition, machine.reflectorRing);
#endif
    } else if (machine.wheels[0] == WIDE_D_ID)
      contact = ukwDContact(contact);
    else {
      uint8_t reflector = machine.wheels[0] == WIDE_A_ID ? 2 : machine.wheels[0] - WIDE_B_ID;
      contact = pgm_read_byte(&wideReflectorWirings[reflector][contact]) - 'A';
    }
  }
  for (uint8_t slot = firstSlot; slot <= 4; slot++) contact = rotorContact(contact, slot, true);
#if ENIGMA_ENABLE_SWISS_K || ENIGMA_ENABLE_RAILWAY
  if (modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY))
    contact = commercialEntryOut(contact);
#endif
  if (modelHas(MODEL_PLUGBOARD))
    contact = useUhr ? uhrSwap(contact, true) : plugboardSwap(contact);
  return 'A' + contact;
}


int8_t ringIndexForRoller(int8_t rollerId) {
  if (rollerId >= 0 && rollerId <= 3) return rollerId;       // Beta, I-III
  if (rollerId >= 5 && rollerId <= 10) return rollerId - 1;  // IV-VIII, Gamma
  return -1;
}


bool turnRotor(int rotorIndex, int direction) {
  if (rotorIndex < 0 || rotorIndex >= 4 || machine.wheels[rotorIndex + 1] < 0) return false;
  int value = machine.positions[rotorIndex] - 'A' + direction;
  if (value < 0) value += 26;
  if (value >= 26) value -= 26;
  machine.positions[rotorIndex] = 'A' + value;
  return true;
}

bool turnReflector(int direction) {
  if (!(modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY)) || machine.wheels[0] < 0) return false;
  int value = machine.reflectorPosition - 'A' + direction;
  if (value < 0) value += 26;
  if (value >= 26) value -= 26;
  machine.reflectorPosition = 'A' + value;
  return true;
}

static char nextRotorLetter(char letter) { return letter == 'Z' ? 'A' : letter + 1; }

uint8_t advanceRotors() {
  if (!machineComplete()) return 0;
  const bool rightAtNotch = rotorAtTurnover(machine.wheels[4], machine.positions[3]);
  const bool middleAtNotch = rotorAtTurnover(machine.wheels[3], machine.positions[2]);
  uint8_t moved = 1 << 3;
  if (middleAtNotch) {
    machine.positions[1] = nextRotorLetter(machine.positions[1]);
    moved |= 1 << 1;
  }
  if (rightAtNotch || middleAtNotch) {
    machine.positions[2] = nextRotorLetter(machine.positions[2]);
    moved |= 1 << 2;
  }
  machine.positions[3] = nextRotorLetter(machine.positions[3]);
  return moved;
}
