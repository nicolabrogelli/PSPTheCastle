// Piattaforma di prova (Linux/WSL): esegue un copione di tasti e salva screenshot PPM.
//   castle_host copione.txt cartella
// Righe del copione, in ordine di frame:
//   <frame> pad <maschera PAD_* in esadecimale>
//   <frame> room <n>        disegna la stanza n
//   <frame> shot <nome>     salva nome.ppm
//   <frame> pos             stampa stanza e posizione del giocatore
//   <frame> end
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "v9_virtual.h"
#include "psg.h"

extern void CastleMain(void);
extern void drawLevel(uint8_t level);
extern void Host_PrintPlayer(int frame);

static FILE *s_Script, *s_Audio;
static const char *s_Out;
static int s_Frame, s_Next = -1;
static char s_Cmd[16], s_Arg[64];
static uint32_t s_Pad;
static bool s_Paused;

static void nextCommand(void)
{
	char line[128];
	s_Next = -1;
	while (fgets(line, sizeof(line), s_Script))
	{
		s_Arg[0] = 0;
		if (sscanf(line, "%d %15s %63s", &s_Next, s_Cmd, s_Arg) >= 2)
			return;
	}
	Platform_Exit();
}

static void shot(void)
{
	static uint8_t px[SCREEN_W * SCREEN_H];
	uint32_t pal[256] = { 0 };
	char path[512];
	V9V_Render(px, SCREEN_W, s_Paused);
	V9V_GetPalette(pal, s_Paused);
	snprintf(path, sizeof(path), "%s/%s.ppm", s_Out, s_Arg);
	FILE *f = fopen(path, "wb");
	if (!f) { perror(path); exit(1); }
	fprintf(f, "P6 %d %d 255\n", SCREEN_W, SCREEN_H);
	for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
	{
		uint8_t rgb[3] = { pal[px[i]], pal[px[i]] >> 8, pal[px[i]] >> 16 };
		fwrite(rgb, 1, 3, f);
	}
	fclose(f);
}

void Platform_Present(bool paused)
{
	int16_t pcm[735];
	Psg_Generate(pcm, 735, 44100);
	fwrite(pcm, 2, 735, s_Audio);
	s_Paused = paused;
	s_Frame++;
}

uint32_t Platform_ReadPad(void)
{
	while (s_Next >= 0 && s_Next <= s_Frame)
	{
		if (!strcmp(s_Cmd, "pad"))       s_Pad = strtoul(s_Arg, NULL, 16);
		else if (!strcmp(s_Cmd, "room")) drawLevel(atoi(s_Arg));
		else if (!strcmp(s_Cmd, "shot")) shot();
		else if (!strcmp(s_Cmd, "pos"))  Host_PrintPlayer(s_Frame);
		else                             Platform_Exit();
		nextCommand();
	}
	return s_Pad;
}

void Platform_Exit(void)
{
	fclose(s_Audio);
	printf("fine: %d frame\n", s_Frame);
	exit(0);
}

int main(int argc, char **argv)
{
	char path[512];
	if (argc < 3 || !(s_Script = fopen(argv[1], "r")))
	{
		fprintf(stderr, "uso: castle_host copione.txt cartella\n");
		return 1;
	}
	s_Out = argv[2];
	snprintf(path, sizeof(path), "%s/audio.raw", s_Out);
	if (!(s_Audio = fopen(path, "wb"))) { perror(path); return 1; }
	nextCommand();
	CastleMain();
	return 0;
}
