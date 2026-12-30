// Implementazione della parte di MSXgl usata dal gioco (vedi ../compat/).
// La logica del pawn segue engine/src/game_pawn.c di MSXgl, di
// Guillaume 'Aoineko' Blanchard (CC BY-SA), con la configurazione di msxgl_config.h.
// Gli header di sistema vanno prima: compat/core.h neutralizza __asm__
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../compat/msxgl.h"
#include "../compat/game.h"
#include "../compat/game_pawn.h"
#include "platform.h"
#include "psg.h"

//=============================================================================
// VRAM TMS9918 (mappa logica del gioco)
//=============================================================================
static u8 s_VRAM[0x4000];

u8 VDP_Peek_16K(u16 addr) { return s_VRAM[addr & 0x3FFF]; }
void VDP_Poke_16K(u8 value, u16 addr) { s_VRAM[addr & 0x3FFF] = value; }
void VDP_WriteVRAM_16K(const void *src, u16 dest, u16 count)
{
	const u8 *s = src;
	while (count--)
		VDP_Poke_16K(*s++, dest++);
}
void VDP_ReadVRAM_16K(u16 src, void *dest, u16 count)
{
	u8 *d = dest;
	while (count--)
		*d++ = VDP_Peek_16K(src++);
}
void VDP_FillVRAM_16K(u8 value, u16 dest, u16 count)
{
	while (count--)
		VDP_Poke_16K(value, dest++);
}
void VDP_ClearVRAM(void) { memset(s_VRAM, 0, sizeof(s_VRAM)); }

// Gli attributi degli sprite TMS vanno mantenuti: stanno subito dopo la name table
// e getTile() li legge quando un oggetto esce dal bordo inferiore, come su MSX.
void VDP_SetSpritePosition(u8 index, u8 x, u8 y)
{
	VDP_Poke_16K(y, g_SpriteAttributeLow + index * 4);
	VDP_Poke_16K(x, g_SpriteAttributeLow + index * 4 + 1);
}
void VDP_SetSpriteSM1(u8 index, u8 x, u8 y, u8 shape, u8 color)
{
	VDP_SetSpritePosition(index, x, y);
	VDP_Poke_16K(shape, g_SpriteAttributeLow + index * 4 + 2);
	VDP_Poke_16K(color, g_SpriteAttributeLow + index * 4 + 3);
}
void VDP_HideSprite(u8 index) { VDP_Poke_16K(213, g_SpriteAttributeLow + index * 4); }
void VDP_HideAllSprites(void) { loop(i, 32) VDP_HideSprite(i); }

//=============================================================================
// Memoria, stringhe, testo
//=============================================================================
void Mem_Set(u8 value, void *dest, u16 size) { memset(dest, value, size); }
void Mem_Copy(const void *src, void *dest, u16 size) { memcpy(dest, src, size); }

void String_Format(c8 *dest, const c8 *format, ...)
{
	va_list args;
	va_start(args, format);
	vsprintf(dest, format, args);
	va_end(args);
}

Print_Data g_PrintData;

bool Print_SetMode(u8 mode) { (void)mode; return TRUE; }
void Print_Initialize(void) {}
void Print_SetColor(u8 text, u8 bg) { (void)text; (void)bg; }
void Print_SetPosition(u8 x, u8 y) { g_PrintData.CursorX = x; g_PrintData.CursorY = y; }
void Print_SetFontEx(u8 patX, u8 patY, u8 sizeX, u8 sizeY, u8 first, u8 last, const void *patterns)
{
	(void)patX; (void)patY; (void)sizeX; (void)sizeY; (void)patterns;
	g_PrintData.CharFirst = first;
	g_PrintData.CharLast = last;
}

void Print_DrawChar(u8 chr)
{
	if (chr >= 'a' && chr <= 'z')
		chr -= 'a' - 'A';
	if (chr < g_PrintData.CharFirst || chr > g_PrintData.CharLast)
		chr = g_PrintData.CharFirst;
	VDP_Poke_16K(chr - g_PrintData.CharFirst + g_PrintData.PatternOffset,
	             g_ScreenLayoutLow + g_PrintData.CursorY * 32 + g_PrintData.CursorX);
	g_PrintData.CursorX++;
}

// Testi che nominano i tasti dell'MSX: stessa lunghezza, tasti della PSP
static const c8 *const s_Labels[][2] = {
	{ "PUSH SPACE KEY",           " PRESS START  " },
	{ "UP/DOWN:LETTER  SPACE:OK", "UP/DOWN:LETTER   X:OK   " },
	{ "SPACE - MAIN MENU",        "START - MAIN MENU" },
	{ "SPACE - PASS TURN",        "START - PASS TURN" },
};

void Print_DrawText(const c8 *str)
{
	loop(i, numberof(s_Labels))
		if (!strcmp(str, s_Labels[i][0]))
			str = s_Labels[i][1];
	while (*str)
		Print_DrawChar(*str++);
}

//=============================================================================
// Macchina a stati, frame e input
//=============================================================================
#define MAX_POLLS_PER_FRAME 8
#define DISPLAY_HZ 60

// Frequenza dell'interrupt video dell'MSX simulato (make MSX_HZ=60 per un MSX NTSC).
// Il gioco salta un interrupt su sei: 50 -> circa 42 aggiornamenti al secondo, come
// sul Philips VG-8020; 60 -> 50 aggiornamenti al secondo.
#ifndef MSX_HZ
#define MSX_HZ 50
#endif

extern bool State_Game();

// Uscita del player musicale del gioco (audio.c)
extern u16 g_AudioPeriod[3];
extern u8 g_AudioVol[3];
extern u8 g_AudioMixer;
extern u8 g_AudioNoise;

static GameState s_State;
static callback s_VBlankCB;
static u32 s_Pad;           // Tasti premuti in questo frame
static u32 s_PadIgnore;     // Tasti da ignorare finche' non vengono rilasciati
static u8 s_Polls;          // Letture dell'input dall'ultimo frame

void Game_SetState(GameState state)
{
	// Uscendo dal gioco i tasti ancora premuti non devono chiudere subito
	// la schermata seguente (es. l'azione che apre l'ultima porta)
	if (s_State == (GameState)State_Game && state != s_State)
		s_PadIgnore = 0xFFFFFFFF;
	s_State = state;
}

void Game_MainLoop(u8 screenMode)
{
	(void)screenMode;
	while (s_State)
		s_State();
}

void Game_Release(void) {}
void Bios_SetHookCallback(u16 hook, callback cb) { (void)hook; s_VBlankCB = cb; }
void Bios_Exit(u8 code) { (void)code; Platform_Exit(); }

/** Aggiorna i tasti; restituisce quelli appena premuti */
static u32 updatePad(void)
{
	u32 raw = Platform_ReadPad();
	s_PadIgnore &= raw;
	u32 prev = s_Pad;
	s_Pad = raw & ~s_PadIgnore;
	return s_Pad & ~prev;
}

static void updatePsg(bool mute)
{
	loop(c, 3)
	{
		g_PsgRegs.Period[c] = g_AudioPeriod[c];
		g_PsgRegs.Vol[c] = mute ? 0 : g_AudioVol[c];
	}
	g_PsgRegs.Noise = g_AudioNoise;
	g_PsgRegs.Mixer = g_AudioMixer;
}

bool Runtime_WaitFrame(void)
{
	static u8 phase;
	s_Polls = 0;
	do
	{
		Platform_Present(FALSE);
		phase += MSX_HZ;
	} while (phase < DISPLAY_HZ);
	phase -= DISPLAY_HZ;

	if ((updatePad() & PAD_START) && s_State == (GameState)State_Game)
	{
		updatePsg(TRUE);
		do
			Platform_Present(TRUE);
		while (!(updatePad() & PAD_START));
	}

	if (s_VBlankCB)
		s_VBlankCB(); // Come l'interrupt dell'MSX: g_VBlank e musica
	updatePsg(FALSE);
	return TRUE;
}

/** Le schermate finali leggono i tasti in un ciclo senza attese: qui avanzano i frame */
static void countPoll(void)
{
	if (++s_Polls > MAX_POLLS_PER_FRAME)
		Runtime_WaitFrame();
}

u8 Keyboard_Read(u8 row)
{
	countPoll();
	bool inGame = s_State == (GameState)State_Game;
	u8 v = 0xFF;
	if (row == 8)
	{
		if (s_Pad & PAD_LEFT)   v &= ~KEY_FLAG(KEY_LEFT);
		if (s_Pad & PAD_RIGHT)  v &= ~KEY_FLAG(KEY_RIGHT);
		if (s_Pad & PAD_UP)     v &= ~KEY_FLAG(KEY_UP);
		if (s_Pad & PAD_DOWN)   v &= ~KEY_FLAG(KEY_DOWN);
		// Nel gioco SPAZIO e' solo l'azione; nelle altre schermate confermano anche X e START
		if (s_Pad & (inGame ? PAD_ACTION : PAD_ACTION | PAD_JUMP | PAD_START))
			v &= ~KEY_FLAG(KEY_SPACE);
	}
	return v;
}

u8 Joystick_Read(u8 port)
{
	(void)port;
	return (s_Pad & PAD_JUMP) ? (u8)~JOY_INPUT_TRIGGER_A : 0xFF;
}
u8 Joystick_GetDirection(u8 port) { return JOY_GET_DIR(Joystick_Read(port)); }
bool Joystick_IsButtonPressed(u8 port, u8 trigger) { return !(Joystick_Read(port) & trigger); }

//=============================================================================
// Pawn: animazione, collisioni con le tile e bordi
//=============================================================================
#define BOUND        16
#define BORDER_MAX_Y 184

void GamePawn_Initialize(Game_Pawn *pawn, const Game_Sprite *list, u8 num, u8 id, const Game_Action *actions)
{
	(void)id;
	memset(pawn, 0, sizeof(*pawn));
	pawn->SpriteList = list;
	pawn->SpriteNum = num;
	pawn->ActionList = actions;
}

void GamePawn_InitializePhysics(Game_Pawn *pawn, Game_PhysicsCB pcb, Game_CollisionCB ccb, u8 boundX, u8 boundY)
{
	(void)boundX; (void)boundY;
	pawn->PhysicsCB = pcb;
	pawn->CollisionCB = ccb;
}

void GamePawn_SetPosition(Game_Pawn *pawn, u8 x, u8 y)
{
	pawn->PositionX = x;
	pawn->PositionY = y;
	pawn->MoveX = pawn->MoveY = 0;
}

void GamePawn_SetAction(Game_Pawn *pawn, u8 id)
{
	if (pawn->ActionId != id)
	{
		pawn->ActionId = id;
		pawn->AnimTimer = pawn->AnimStep = 0;
	}
}

void GamePawn_SetMovement(Game_Pawn *pawn, i8 dx, i8 dy)
{
	pawn->MoveX = dx;
	pawn->MoveY = dy;
	pawn->Moving = TRUE;
}

/** Verifica la tile che contiene il pixel indicato; ne restituisce il codice in *tile */
static bool hitTile(Game_Pawn *pawn, int px, int py, u8 *tile)
{
	*tile = VDP_Peek_16K(g_ScreenLayoutLow + (py / 8) * 32 + px / 8);
	return pawn->CollisionCB(*tile);
}

static void updatePhysics(Game_Pawn *pawn)
{
	u8 x = pawn->PositionX + pawn->MoveX;
	u8 y = pawn->PositionY + pawn->MoveY;
	u8 tile;

	if (pawn->MoveY < 0) // Su
	{
		if (y > pawn->PositionY)
			y = 0; // Bordo superiore
		else if (hitTile(pawn, x + BOUND / 2, y, &tile))
		{
			pawn->PhysicsCB(PAWN_PHYSICS_COL_UP, tile);
			y = (y / 8) * 8 + 8;
		}
	}
	else // Giu' oppure fermo: controlla il pavimento al 25% e al 75% della larghezza
	{
		bool falling = pawn->MoveY > 0;
		if (y + BOUND >= BORDER_MAX_Y)
		{
			if (falling)
			{
				pawn->PhysicsCB(PAWN_PHYSICS_BORDER_DOWN, 0);
				y = BORDER_MAX_Y - BOUND;
			}
		}
		else
		{
			bool floor = hitTile(pawn, x + BOUND / 4, y + BOUND, &tile)
			          || hitTile(pawn, x + BOUND - BOUND / 4, y + BOUND, &tile);
			if (falling && floor)
			{
				pawn->PhysicsCB(PAWN_PHYSICS_COL_DOWN, tile);
				y = ((y + BOUND) / 8) * 8 - BOUND;
			}
			else if (!falling && !floor)
				pawn->PhysicsCB(PAWN_PHYSICS_FALL, tile);
		}
	}

	if (pawn->MoveX > 0) // Destra
	{
		if ((u8)(x + BOUND) < pawn->PositionX)
			pawn->PhysicsCB(PAWN_PHYSICS_BORDER_RIGHT, 0);
		else if (hitTile(pawn, x + BOUND, y + BOUND / 2, &tile))
		{
			pawn->PhysicsCB(PAWN_PHYSICS_COL_RIGHT, tile);
			x = ((x + BOUND) / 8) * 8 - BOUND;
		}
	}
	else if (pawn->MoveX < 0) // Sinistra
	{
		if (x > pawn->PositionX)
			pawn->PhysicsCB(PAWN_PHYSICS_BORDER_LEFT, 0);
		else if (hitTile(pawn, x, y + BOUND / 2, &tile))
		{
			pawn->PhysicsCB(PAWN_PHYSICS_COL_LEFT, tile);
			x = (x / 8) * 8 + 8;
		}
	}

	pawn->PositionX = x;
	pawn->PositionY = y;
}

void GamePawn_Update(Game_Pawn *pawn)
{
	const Game_Action *act = &pawn->ActionList[pawn->ActionId];

	if (pawn->AnimTimer >= act->FrameList[pawn->AnimStep].Duration)
	{
		pawn->AnimTimer = 0;
		pawn->AnimStep++;
	}
	if (pawn->AnimStep >= act->FrameNum)
	{
		if (!act->Loop)
		{
			GamePawn_SetAction(pawn, 0);
			return;
		}
		pawn->AnimTimer = pawn->AnimStep = 0;
	}

	const Game_Frame *frame = &act->FrameList[pawn->AnimStep];
	if (frame->Event)
		frame->Event();
	pawn->AnimFrame = frame->Id;
	pawn->AnimTimer++;

	if (pawn->Moving)
	{
		updatePhysics(pawn);
		pawn->Moving = FALSE;
	}
}

void GamePawn_Draw(Game_Pawn *pawn)
{
	loop(i, pawn->SpriteNum)
	{
		const Game_Sprite *s = &pawn->SpriteList[i];
		VDP_SetSpritePosition(s->SpriteID, pawn->PositionX + s->OffsetX, pawn->PositionY + s->OffsetY - 1);
		VDP_Poke_16K(pawn->AnimFrame + s->DataOffset, g_SpriteAttributeLow + s->SpriteID * 4 + 2);
	}
}
