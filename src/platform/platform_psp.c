// Piattaforma PSP: video (GU), tasti, audio, uscita con HOME
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspaudio.h>
#include <pspthreadman.h>
#include "platform.h"
#include "v9_virtual.h"
#include "psg.h"

PSP_MODULE_INFO("The Castle", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(1024);

extern void CastleMain(void); // main() di gioco.c, rinominata nel Makefile

//=============================================================================
// Video
//=============================================================================
#define LCD_W 480
#define LCD_H 272
#define BUF_W 512
#define FRAME_BYTES (BUF_W * LCD_H * 4)

typedef struct { float u, v; float x, y, z; } Vertex;

static const struct { short w, h; } s_Views[] = {
	{ 363, 272 },   // Schermo intero in altezza, proporzioni originali 4:3
	{ 480, 272 },   // Allargato su tutto lo schermo
	{ 256, 192 },   // Pixel 1:1
};
static int s_View;

static unsigned int __attribute__((aligned(16))) s_List[4096];
static uint8_t  __attribute__((aligned(64))) s_Screen[256 * 256];
static uint32_t __attribute__((aligned(64))) s_Clut[256];

static void videoInit(void)
{
	sceGuInit();
	sceGuStart(GU_DIRECT, s_List);
	sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
	sceGuDispBuffer(LCD_W, LCD_H, (void *)FRAME_BYTES, BUF_W);
	sceGuOffset(2048 - LCD_W / 2, 2048 - LCD_H / 2);
	sceGuViewport(2048, 2048, LCD_W, LCD_H);
	sceGuScissor(0, 0, LCD_W, LCD_H);
	sceGuEnable(GU_SCISSOR_TEST);
	sceGuDisable(GU_DEPTH_TEST);
	sceGuEnable(GU_TEXTURE_2D);
	sceGuTexWrap(GU_CLAMP, GU_CLAMP);
	sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
	sceGuFinish();
	sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
	sceDisplayWaitVblankStart();
	sceGuDisplay(GU_TRUE);
}

void Platform_Present(bool paused)
{
	V9V_Render(s_Screen, 256, paused);
	V9V_GetPalette(s_Clut, paused);
	sceKernelDcacheWritebackRange(s_Screen, sizeof(s_Screen));
	sceKernelDcacheWritebackRange(s_Clut, sizeof(s_Clut));

	int w = s_Views[s_View].w, h = s_Views[s_View].h;
	int filter = (w == SCREEN_W) ? GU_NEAREST : GU_LINEAR;

	sceGuStart(GU_DIRECT, s_List);
	sceGuClearColor(0xFF000000);
	sceGuClear(GU_COLOR_BUFFER_BIT);
	sceGuClutMode(GU_PSM_8888, 0, 0xFF, 0);
	sceGuClutLoad(256 / 8, s_Clut);
	sceGuTexMode(GU_PSM_T8, 0, 0, GU_FALSE);
	sceGuTexImage(0, 256, 256, 256, s_Screen);
	sceGuTexFlush(); // Stesso indirizzo, contenuto nuovo a ogni frame
	sceGuTexFilter(filter, filter);
	Vertex *v = sceGuGetMemory(2 * sizeof(Vertex));
	v[0] = (Vertex){ 0, 0, (LCD_W - w) / 2, (LCD_H - h) / 2, 0 };
	v[1] = (Vertex){ SCREEN_W, SCREEN_H, (LCD_W - w) / 2 + w, (LCD_H - h) / 2 + h, 0 };
	sceGuDrawArray(GU_SPRITES, GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, v);
	sceGuFinish();
	sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

	sceDisplayWaitVblankStart();
	sceGuSwapBuffers();
}

//=============================================================================
// Tasti
//=============================================================================
#define ANALOG_DEAD 56

uint32_t Platform_ReadPad(void)
{
	static unsigned int prev;
	SceCtrlData d;
	sceCtrlPeekBufferPositive(&d, 1);

	if ((d.Buttons & PSP_CTRL_SELECT) && !(prev & PSP_CTRL_SELECT))
		s_View = (s_View + 1) % (int)(sizeof(s_Views) / sizeof(s_Views[0]));
	prev = d.Buttons;

	uint32_t pad = 0;
	if ((d.Buttons & PSP_CTRL_LEFT)  || d.Lx < 128 - ANALOG_DEAD) pad |= PAD_LEFT;
	if ((d.Buttons & PSP_CTRL_RIGHT) || d.Lx > 128 + ANALOG_DEAD) pad |= PAD_RIGHT;
	if (d.Buttons & PSP_CTRL_UP)    pad |= PAD_UP;
	if (d.Buttons & PSP_CTRL_DOWN)  pad |= PAD_DOWN;
	if (d.Buttons & PSP_CTRL_CROSS) pad |= PAD_JUMP;
	if (d.Buttons & (PSP_CTRL_SQUARE | PSP_CTRL_CIRCLE)) pad |= PAD_ACTION;
	if (d.Buttons & PSP_CTRL_START) pad |= PAD_START;
	return pad;
}

//=============================================================================
// Audio
//=============================================================================
#define AUDIO_SAMPLES 256

static int audioThread(SceSize args, void *argp)
{
	static int16_t buf[2][AUDIO_SAMPLES] __attribute__((aligned(64)));
	(void)args; (void)argp;
	int ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_SAMPLES, PSP_AUDIO_FORMAT_MONO);
	if (ch < 0)
		return ch;
	for (int b = 0;; b ^= 1)
	{
		Psg_Generate(buf[b], AUDIO_SAMPLES, 44100);
		sceAudioOutputBlocking(ch, PSP_AUDIO_VOLUME_MAX, buf[b]);
	}
	return 0;
}

//=============================================================================
// Avvio e uscita
//=============================================================================
static int exitCallback(int arg1, int arg2, void *common)
{
	(void)arg1; (void)arg2; (void)common;
	sceKernelExitGame();
	return 0;
}

static int callbackThread(SceSize args, void *argp)
{
	(void)args; (void)argp;
	int id = sceKernelCreateCallback("exit", exitCallback, NULL);
	sceKernelRegisterExitCallback(id);
	sceKernelSleepThreadCB();
	return 0;
}

static void startThread(const char *name, SceKernelThreadEntry entry, int priority)
{
	int id = sceKernelCreateThread(name, entry, priority, 0x4000, PSP_THREAD_ATTR_USER, NULL);
	if (id >= 0)
		sceKernelStartThread(id, 0, NULL);
}

void Platform_Exit(void) { sceKernelExitGame(); }

int main(int argc, char *argv[])
{
	(void)argc; (void)argv;
	startThread("exit_cb", callbackThread, 0x11);
	sceCtrlSetSamplingCycle(0);
	sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
	videoInit();
	startThread("psg", audioThread, 0x12);
	CastleMain();
	return 0;
}
