// Sostituto PSP di "v9990.c", incluso da video_v9990.c al posto del modulo
// di MSXgl: le scritture vanno nella V9990 virtuale di ../platform/v9_render.c.
#include "../platform/v9_virtual.h"

#define V9_P1_PGT_A   V9V_PGT_A
#define V9_P1_PGT_B   V9V_PGT_B
#define V9_P1_PNT_A   V9V_PNT_A
#define V9_P1_PNT_B   V9V_PNT_B
#define V9_P1_SPAT    V9V_SPAT
#define V9_P1_SGT_08000        0x02
#define V9_SPAT_INFO_DISABLE   V9V_SPR_DISABLE
#define V9_SPAT_INFO_PALETTE(p) ((p) << 6)
#define V9_R08_DISP_ON 0x80
#define V9_P15        0x6F
#define V9_MODE_P1    0
#define V9_INT_NONE   0

static void V9_SetWriteAddress(u32 a)      { g_V9VAddr = a; }
static void V9_Poke_CurrentAddr(u8 v)      { *V9_PortPtr() = v; }
static void V9_Poke16_CurrentAddr(u16 v)   { *V9_PortPtr() = (u8)v; *V9_PortPtr() = (u8)(v >> 8); }
static void V9_Poke(u32 a, u8 v)           { g_V9VAddr = a; V9_Poke_CurrentAddr(v); }
static void V9_Poke16(u32 a, u16 v)        { g_V9VAddr = a; V9_Poke16_CurrentAddr(v); }
static void V9_FillVRAM16(u32 a, u16 v, u16 n) { g_V9VAddr = a; while (n--) V9_Poke16_CurrentAddr(v); }
static void V9_SetPaletteEntry(u8 i, const u8 *rgb)
{
	for (u8 c = 0; c < 3; c++)
		g_V9VPalette[i & 63][c] = rgb[c] & 0x1F;
}
static void V9_SetRegister(u8 reg, u8 v)   { if (reg == 8) g_V9VDisplay = (v & V9_R08_DISP_ON) != 0; }
static bool V9_Detect(void)                { return TRUE; }

// Fissi in questo gioco: il renderer li da' per scontati (modo P1, livello A con
// palette 0, livello B con palette 3, area di gioco 256x192 spostata di 10 righe)
#define V9_SetPort(p, v)            ((void)0)
#define V9_SetScreenMode(m)         ((void)0)
#define V9_SetInterrupt(i)          ((void)0)
#define V9_SetBackgroundColor(c)    ((void)0)
#define V9_SelectPaletteP1(a, b)    ((void)0)
#define V9_SetSpritePatternAddr(a)  ((void)0)
#define V9_SetScrollingX(v)         ((void)0)
#define V9_SetScrollingY(v)         ((void)0)
#define V9_SetScrollingBX(v)        ((void)0)
#define V9_SetScrollingBY(v)        ((void)0)
