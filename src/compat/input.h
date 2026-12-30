// Sostituto PSP di "input.h": tastiera e joystick MSX simulati dai tasti PSP.
#pragma once
#include "core.h"

#define MAKE_KEY(r, b)  (((b) << 4) | (r))
#define KEY_FLAG(key)   (1 << ((key) >> 4))
#define IS_KEY_PRESSED(row, key) (((row) & KEY_FLAG(key)) == 0)
enum
{
	KEY_ESC   = MAKE_KEY(7, 2), KEY_RETURN = MAKE_KEY(7, 7),
	KEY_SPACE = MAKE_KEY(8, 0), KEY_LEFT   = MAKE_KEY(8, 4), KEY_UP = MAKE_KEY(8, 5),
	KEY_DOWN  = MAKE_KEY(8, 6), KEY_RIGHT  = MAKE_KEY(8, 7)
};

// JOY_PORT_x sono ridefiniti (con valori diversi) da gioco.h: qui sono ignorati
#ifndef JOY_PORT_1
#define JOY_PORT_1 0b00000011
#define JOY_PORT_2 0b01001100
#endif
#define JOY_INPUT_DIR_UP     1
#define JOY_INPUT_DIR_DOWN   2
#define JOY_INPUT_DIR_LEFT   4
#define JOY_INPUT_DIR_RIGHT  8
#define JOY_INPUT_TRIGGER_A 16
#define JOY_INPUT_TRIGGER_B 32
#define JOY_GET_DIR(in)     (~(in) & 0x0F)
#define JOY_GET_A(in)       (((in) & JOY_INPUT_TRIGGER_A) == 0)

u8   Keyboard_Read(u8 row);            // bit a 0 = tasto premuto
u8   Joystick_Read(u8 port);           // bit a 0 = premuto
u8   Joystick_GetDirection(u8 port);
bool Joystick_IsButtonPressed(u8 port, u8 trigger);
