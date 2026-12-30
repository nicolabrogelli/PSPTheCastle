// Renderer software del modo P1 della V9990: fondale (B), tile (A), sprite 16x16.
#include "v9_virtual.h"
#include <string.h>

uint8_t  g_V9VRAM[V9V_SIZE];
uint32_t g_V9VAddr;
uint8_t  g_V9VPalette[64][3];
bool     g_V9VDisplay;

#define PAUSE_COLOR 64  // Indice extra, non toccato dal gioco

uint8_t *V9_PortPtr()
{
	uint8_t *p = &g_V9VRAM[g_V9VAddr & (V9V_SIZE - 1)];
	g_V9VAddr++;
	return p;
}

/** Disegna un blocco 4bpp (coppia di pixel per byte, 128 byte per riga); 0 = trasparente */
static void blit(uint8_t *dst, int pitch, const uint8_t *src, int x, int y, int size, uint8_t pal, int solid)
{
	for (int r = 0; r < size; r++, src += 128)
	{
		if (y + r < 0 || y + r >= SCREEN_H)
			continue;
		uint8_t *line = dst + (y + r) * pitch;
		for (int c = 0; c < size; c++)
		{
			uint8_t px = (c & 1) ? (src[c >> 1] & 15) : (src[c >> 1] >> 4);
			if (px && x + c < SCREEN_W)
				line[x + c] = solid ? solid : (pal | px);
		}
	}
}

static void drawTile(uint8_t *dst, int pitch, uint32_t pgt, unsigned n, int x, int y, uint8_t pal, int solid)
{
	blit(dst, pitch, &g_V9VRAM[pgt + (n / 32) * 1024 + (n % 32) * 4], x, y, 8, pal, solid);
}

static void drawLayer(uint8_t *dst, int pitch, uint32_t pnt, uint32_t pgt, uint8_t pal)
{
	for (int y = 0; y < SCREEN_H / 8; y++)
		for (int x = 0; x < SCREEN_W / 8; x++)
		{
			const uint8_t *cell = &g_V9VRAM[pnt + (y * 64 + x) * 2];
			unsigned n = cell[0] | ((cell[1] & 0x1F) << 8);
			drawTile(dst, pitch, pgt, n, x * 8, y * 8, pal, 0);
		}
}

void V9V_Render(uint8_t *dst, int pitch, bool paused)
{
	for (int y = 0; y < SCREEN_H; y++)
		memset(dst + y * pitch, 0, SCREEN_W);
	if (!g_V9VDisplay)
		return;

	drawLayer(dst, pitch, V9V_PNT_B, V9V_PGT_B, 48);
	drawLayer(dst, pitch, V9V_PNT_A, V9V_PGT_A, 0);

	// Lo sprite 0 (giocatore) ha la priorita' piu' alta: va disegnato per ultimo
	for (int i = 124; i >= 0; i--)
	{
		const uint8_t *s = &g_V9VRAM[V9V_SPAT + i * 4];
		if (s[3] & V9V_SPR_DISABLE)
			continue;
		int y = (s[0] >= 240 ? s[0] - 256 : s[0]) + 1 - V9V_OFFSET_Y; // visibile una riga sotto Y
		int x = s[2] | ((s[3] & 3) << 8);
		blit(dst, pitch, &g_V9VRAM[V9V_SGT + (s[1] / 16) * 2048 + (s[1] % 16) * 8],
		     x, y, 16, (s[3] >> 6) << 4, 0);
	}

	if (paused)
	{
		static const char text[] = "PAUSE";
		for (int i = 0; i < 5; i++) // Il font del gioco parte dalla tile 192 (spazio)
			drawTile(dst, pitch, V9V_PGT_A, 192 + text[i] - ' ', 108 + i * 8, 92, 0, PAUSE_COLOR);
	}
}

void V9V_GetPalette(uint32_t *abgr, bool paused)
{
	for (int i = 0; i < 64; i++)
	{
		uint32_t c[3];
		for (int k = 0; k < 3; k++)
		{
			uint32_t v = g_V9VPalette[i][k];
			c[k] = ((v << 3) | (v >> 2)) >> (paused ? 1 : 0);
		}
		abgr[i] = 0xFF000000u | (c[2] << 16) | (c[1] << 8) | c[0];
	}
	abgr[0] = 0xFF000000u;
	abgr[PAUSE_COLOR] = 0xFFFFFFFFu;
}
