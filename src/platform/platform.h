// Interfaccia tra il runtime (indipendente dalla macchina) e la piattaforma (PSP o host)
#pragma once
#include <stdint.h>
#include <stdbool.h>

enum
{
	PAD_UP = 1, PAD_DOWN = 2, PAD_LEFT = 4, PAD_RIGHT = 8,
	PAD_JUMP = 16,      // Croce
	PAD_ACTION = 32,    // Quadrato o Cerchio
	PAD_START = 64
};

uint32_t Platform_ReadPad(void);
void     Platform_Present(bool paused);     // Disegna il quadro e attende il V-Blank (60 Hz)
void     Platform_Exit(void);
