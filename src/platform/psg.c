#include "psg.h"

#define PSG_TICK_HZ 223722      // 1789773 Hz / 8

volatile PsgRegs g_PsgRegs = { .Mixer = 0x3F };

// Volume logaritmico del chip (circa 3 dB per passo), massimo per canale 10000
static const int16_t s_Level[16] = {
	0, 78, 110, 156, 221, 312, 442, 625, 884, 1250, 1768, 2500, 3536, 5000, 7071, 10000 };

void Psg_Generate(int16_t *mono, int samples, int rate)
{
	static uint32_t toneCnt[3], noiseCnt, lfsr = 1, frac;
	static uint8_t toneOut[3];
	static int32_t dc;

	uint32_t period[3];
	int level[3];
	for (int c = 0; c < 3; c++)
	{
		period[c] = g_PsgRegs.Period[c] & 0xFFF;
		if (!period[c])
			period[c] = 1;
		level[c] = s_Level[g_PsgRegs.Vol[c] & 15];
	}
	uint8_t mixer = g_PsgRegs.Mixer;
	uint32_t noisePeriod = (g_PsgRegs.Noise & 31) ? (g_PsgRegs.Noise & 31) * 2 : 2;

	for (int i = 0; i < samples; i++)
	{
		int32_t sum = 0, ticks = 0;
		for (frac += PSG_TICK_HZ; frac >= (uint32_t)rate; frac -= rate)
		{
			if (++noiseCnt >= noisePeriod)
			{
				noiseCnt = 0;
				lfsr = (lfsr >> 1) | (((lfsr ^ (lfsr >> 3)) & 1) << 16);
			}
			for (int c = 0; c < 3; c++)
			{
				if (++toneCnt[c] >= period[c])
				{
					toneCnt[c] = 0;
					toneOut[c] ^= 1;
				}
				if ((toneOut[c] | ((mixer >> c) & 1)) & ((lfsr & 1) | ((mixer >> (c + 3)) & 1)))
					sum += level[c];
			}
			ticks++;
		}
		int32_t out = ticks ? sum / ticks : 0;
		dc += ((out << 8) - dc) >> 9;       // Toglie la componente continua
		mono[i] = (int16_t)(out - (dc >> 8));
	}
}
