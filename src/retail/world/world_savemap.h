#ifndef WORLD_SAVEMAP_H
#define WORLD_SAVEMAP_H

#include "world_private.h"

extern VECTOR g_WorldSavedPosition;
extern s32 g_WorldHighwindRefitted;
extern WorldSavedActor* g_WorldSavedActors;

extern s32 g_WorldExit;
extern s32 g_WorldExitField;
extern s32 g_WorldExitBattle;
extern s32 g_WorldCountdownOn;

void WorldAbortModelLoading(void);
void WorldSetHighwindRefitted(s32 on);
s32 WorldIsHighwindRefitted(void);
s32 WorldGetDataFile(void);
s32 WorldIsBeforeHighwindMusic(void);
s32 WorldGetSavedMap(void);
void WorldReadSavemap(s32* exit, s32* field, s32 isNotSnow);
void WorldWriteSavemap(void);
void WorldGetExit(s32* exit, s32* field, s32* battle);
void WorldRestoreVehicle(void);
void WorldSetFieldToLoad(s32 field);
void WorldSetBattleToLoad(s32 scene);
void WorldStartCountdown(s32 seconds);
void WorldExitToTitle(void);
s32 WorldGetExitKind(void);
s32 WorldGetExitField(void);
s32 WorldGetPcCharModelIdFromParty(void);
void WorldSyncPartyAndPcModel(void);

#endif
