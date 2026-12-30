// V9990 virtuale (modo P1): stato condiviso tra il driver del gioco e il renderer
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define V9V_PGT_A       0x00000
#define V9V_SGT         0x08000
#define V9V_SPAT        0x3FE00
#define V9V_PGT_B       0x40000
#define V9V_PNT_A       0x7C000
#define V9V_PNT_B       0x7E000
#define V9V_SIZE        0x80000
#define V9V_SPR_DISABLE 0x10
#define V9V_OFFSET_Y    10      // V9_OFFSET_Y in video_v9990.c

#define SCREEN_W 256
#define SCREEN_H 192

extern uint8_t  g_V9VRAM[V9V_SIZE];
extern uint32_t g_V9VAddr;
extern uint8_t  g_V9VPalette[64][3];    // RGB, 5 bit per canale
extern bool     g_V9VDisplay;

/** Byte della VRAM all'indirizzo corrente, che poi avanza di uno */
uint8_t *V9_PortPtr();

/** Compone il quadro (indici di palette 0-63), "pitch" byte per riga */
void V9V_Render(uint8_t *dst, int pitch, bool paused);

/** Palette in formato ABGR 8888 (dimezzata in pausa, tranne la scritta) */
void V9V_GetPalette(uint32_t *abgr, bool paused);
