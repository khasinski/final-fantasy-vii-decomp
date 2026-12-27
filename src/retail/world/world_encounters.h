#ifndef WORLD_ENCOUNTERS_H
#define WORLD_ENCOUNTERS_H

#include "world_private.h"

extern s32 g_WorldBattleSteps;  // frames of movement since the last check, negative for a while after entering
extern s32 g_WorldBattleDanger; // grows until there is a battle
extern s32 g_WorldEncountersOn;

void CopyAreaName(s16 area);
s32 WorldGetChocoboRating(void);
s32 WorldIsBattleEscaped(void);
void WorldEncounterInit(void);
void WorldResetStepsAfterEntering(void);
void WorldEncounterDelay(void);
void WorldSetEncounters(s32 on);
void WorldUpdateEncounter(void);

#endif
