// Sostituto PSP di "game_pawn.h". Stessa interfaccia del modulo di MSXgl
// (Guillaume 'Aoineko' Blanchard, CC BY-SA) con la configurazione fissa di
// msxgl_config.h: riquadro 16x16, bordi e punti di collisione inclusi.
#pragma once
#include "core.h"

typedef struct { u8 Id; u8 Duration; callback Event; } Game_Frame;
typedef struct { const Game_Frame *FrameList; u8 FrameNum; u8 Loop : 1; u8 Interrupt : 1; } Game_Action;
typedef struct { u8 SpriteID; i8 OffsetX; i8 OffsetY; u8 DataOffset; u8 Color; u8 Flag; } Game_Sprite;

typedef void (*Game_PhysicsCB)(u8 event, u8 tile);
typedef bool (*Game_CollisionCB)(u8 tile);

enum PAWN_PHYSICS_EVENT
{
	PAWN_PHYSICS_COL_DOWN = 0, PAWN_PHYSICS_COL_UP, PAWN_PHYSICS_COL_RIGHT, PAWN_PHYSICS_COL_LEFT,
	PAWN_PHYSICS_FALL,
	PAWN_PHYSICS_BORDER_DOWN, PAWN_PHYSICS_BORDER_UP, PAWN_PHYSICS_BORDER_RIGHT, PAWN_PHYSICS_BORDER_LEFT
};

typedef struct
{
	const Game_Sprite *SpriteList;
	const Game_Action *ActionList;
	u8 SpriteNum;
	u8 PositionX, PositionY;
	u8 ActionId, AnimFrame, AnimStep, AnimTimer;
	i8 MoveX, MoveY;
	bool Moving;
	Game_PhysicsCB PhysicsCB;
	Game_CollisionCB CollisionCB;
} Game_Pawn;

void GamePawn_Initialize(Game_Pawn *pawn, const Game_Sprite *list, u8 num, u8 id, const Game_Action *actions);
void GamePawn_InitializePhysics(Game_Pawn *pawn, Game_PhysicsCB pcb, Game_CollisionCB ccb, u8 boundX, u8 boundY);
void GamePawn_SetPosition(Game_Pawn *pawn, u8 x, u8 y);
void GamePawn_SetAction(Game_Pawn *pawn, u8 id);
void GamePawn_SetMovement(Game_Pawn *pawn, i8 dx, i8 dy);
void GamePawn_Update(Game_Pawn *pawn);
void GamePawn_Draw(Game_Pawn *pawn);
