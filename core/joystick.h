#pragma once
#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdint.h>
#include <stdbool.h>

#define JOY_LATCH_MASK 0x04
#define JOY_CLK_MASK 0x08

#define NUM_JOYSTICKS 4

extern uint8_t Joystick_data;
extern bool Joystick_slots_enabled[NUM_JOYSTICKS];

bool joystick_init(void); // X16BM: opens the game controllers attached at start
void joystick_add(int index);
void joystick_remove(int index);

// X16BM: bits holds buttons in SNES order: bit 0 B, 1 Y, 2 Select, 3 Start, 4 Up, 5 Down, 6 Left,
// 7 Right, 8 A, 9 X, 10 L, 11 R.
void joystick_button_down(int instance_id, uint16_t bits);
void joystick_button_up(int instance_id, uint16_t bits);

void joystick_set_latch(bool value);
void joystick_set_clock(bool value);

#endif
