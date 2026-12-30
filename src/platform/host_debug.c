// Solo per la versione di prova: accesso allo stato interno del gioco
// Gli header di sistema vanno prima: compat/core.h neutralizza __asm__
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../compat/msxgl.h"
#include "../compat/game_pawn.h"
#include "../game/character.h"

extern struct Character g_Player;
extern u8 g_CurrRoomIdx, g_GameFrame;

void Host_PrintPlayer(int frame)
{
	printf("frame %d stanza %d x %d y %d vite %d punti %d gf %d\n", frame, g_CurrRoomIdx,
	       g_Player.Pawn.PositionX, g_Player.Pawn.PositionY, g_Player.Life, g_Player.Score, g_GameFrame);
}
