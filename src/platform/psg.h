// Emulazione del PSG AY-3-8910 dell'MSX (3 toni + rumore)
#pragma once
#include <stdint.h>

typedef struct
{
	uint16_t Period[3];
	uint8_t  Vol[3];
	uint8_t  Mixer;     // Come il registro 7: bit a 1 = spento
	uint8_t  Noise;
} PsgRegs;

extern volatile PsgRegs g_PsgRegs;      // Aggiornati una volta per frame dal runtime
void Psg_Generate(int16_t *mono, int samples, int rate);
