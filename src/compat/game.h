// Sostituto PSP di "game.h": macchina a stati di MSXgl
#pragma once
#include "core.h"
typedef bool (*GameState)(void);
void Game_SetState(GameState state);
void Game_MainLoop(u8 screenMode);
void Game_Release(void);
