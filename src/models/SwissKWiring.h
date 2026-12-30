#pragma once
#include <Arduino.h>

bool swissAtTurnover(int8_t rollerId, char window);
uint8_t swissRotorContact(uint8_t contact, int8_t rollerId, int16_t shift, bool reverse);
uint8_t swissReflect(uint8_t contact, char position, uint8_t ring);
