// Sostituto PSP di "msxgl.h": la parte di MSXgl usata da The Castle.
// Implementazione in ../platform/msx_runtime.c
#pragma once
#include "core.h"
#include "vdp.h"
#include "input.h"

//--- Memoria e stringhe
void Mem_Set(u8 value, void *dest, u16 size);
void Mem_Copy(const void *src, void *dest, u16 size);
void String_Format(c8 *dest, const c8 *format, ...);

//--- BIOS
#define H_TIMI 0
void Bios_SetHookCallback(u16 hook, callback cb);
void Bios_Exit(u8 code);

//--- Print (modo testo su GRAPHIC1)
#define PRINT_MODE_TEXT 0
typedef struct
{
	u8 CursorX, CursorY;
	u8 CharFirst, CharLast;
	u8 PatternOffset;
} Print_Data;
extern Print_Data g_PrintData;
bool Print_SetMode(u8 mode);
void Print_SetFontEx(u8 patX, u8 patY, u8 sizeX, u8 sizeY, u8 first, u8 last, const void *patterns);
void Print_Initialize(void);
void Print_SetColor(u8 text, u8 bg);
void Print_SetPosition(u8 x, u8 y);
void Print_DrawChar(u8 chr);
void Print_DrawText(const c8 *str);

//--- Attesa del V-Blank: presenta un frame ed esegue la routine di interrupt.
//    Restituisce sempre TRUE (vedi le sostituzioni nel Makefile).
bool Runtime_WaitFrame(void);
