// Sostituto PSP di "vdp.h": i 16 KB di VRAM del TMS9918 restano in RAM perche'
// il gioco usa la name table come mappa logica (collisioni, porte, oggetti).
#pragma once
#include "core.h"

enum
{
	COLOR_BLACK = 1, COLOR_DARK_RED = 6, COLOR_CYAN = 7, COLOR_LIGHT_RED = 9,
	COLOR_DARK_YELLOW = 10, COLOR_MAGENTA = 13, COLOR_WHITE = 15
};

#define VDP_MODE_GRAPHIC1  0
#define VDP_SPRITE_SIZE_16 2

// Indirizzi predefiniti di MSXgl per GRAPHIC1
#define g_ScreenPatternLow   0x0000
#define g_ScreenLayoutLow    0x1800
#define g_SpriteAttributeLow 0x1B00
#define g_ScreenColorLow     0x2000
#define g_SpritePatternLow   0x3800

u8   VDP_Peek_16K(u16 addr);
void VDP_Poke_16K(u8 value, u16 addr);
void VDP_WriteVRAM_16K(const void *src, u16 dest, u16 count);
void VDP_ReadVRAM_16K(u16 src, void *dest, u16 count);
void VDP_FillVRAM_16K(u8 value, u16 dest, u16 count);
void VDP_ClearVRAM(void);
void VDP_SetSpriteSM1(u8 index, u8 x, u8 y, u8 shape, u8 color);
void VDP_SetSpritePosition(u8 index, u8 x, u8 y);
void VDP_HideSprite(u8 index);
void VDP_HideAllSprites(void);

// Il video TMS non si vede: conta solo la V9990
#define VDP_EnableDisplay(e)  ((void)(e))
#define VDP_EnableVBlank(e)   ((void)(e))
#define VDP_SetColor(c)       ((void)(c))
#define VDP_SetSpriteFlag(f)  ((void)(f))
