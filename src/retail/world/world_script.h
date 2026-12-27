#ifndef WORLD_SCRIPT_H
#define WORLD_SCRIPT_H

#include "world_private.h"

typedef struct {
    s32 value;
    u16 kind; // the opcode which pushed it: a literal or one of the memory banks
} WorldScriptValue;

extern VECTOR g_WorldScriptPoints[NUM_WORLD_POINTS];
extern WorldActor* g_WorldScriptActor;
extern s32 g_WorldScriptMoved; // only one step in each frame
extern s32 g_WorldScriptSkipsWaits;
extern u16* g_WorldScriptCode;
extern s32 g_WorldPartyJoined[2]; // models of the members who came
extern s32 g_WorldPartyLeft[2];

extern u8 g_WorldSavedSlots[]; // of the models
extern s32 g_WorldMutex;       // a bit for each kind of loading

extern WorldScripts* g_WorldScripts;
extern WorldScriptValue* g_WorldScriptStack;
extern WorldScriptValue g_WorldScriptValues[];
extern u8* g_WorldScriptBanks[4];
extern u8 g_WorldScriptMemory[64];

// world_script_run.c
void WorldScriptRunAll(void);
void WorldUpdateGroundEvent(void);
s32 WorldScriptIsAnyScriptRuns(void);
void WorldActorsSave(void);
void WorldRestoreEntityPosAndDirFromSavemap(WorldActor* actor);
void WorldBuildPartyChangeLists(u32 before, u32 after);
void WorldStoreChocoboPosition(VECTOR* position);
void WorldMutexInit(void);
s32 WorldAddMutexPriority(s16 priority);
void WorldRemoveMutexPriority(s16 priority);

// world_script_values.c
void WorldScriptInitVariables(WorldScripts* scripts);
void WorldScriptDisableForPcEntity(s32 disabled);
void WorldActorStartScript(s32 model, s32 function);
void WorldStartEvent(s32 event);
void WorldStartGroundEvent(s16 kind, s16 group);
s32 WorldScriptPopStack(void);
void WorldScriptOpcode000Handle(u16 opcode);
void WorldScriptOpcode100Handle(u16 opcode);
s32 WorldScriptOpcode200Handle(u16 opcode);

// world_script.c
s32 WorldScriptOpcode300Handle(u16 opcode);

#endif
