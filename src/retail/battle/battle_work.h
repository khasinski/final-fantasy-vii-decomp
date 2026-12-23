// The names of enemies and attacks grew from 16 to 32 characters after the first Japanese release.
#ifndef BATTLE_WORK_H
#define BATTLE_WORK_H

#include "battle/battle_private.h"

#ifdef RETAIL_JP
#define RETAIL_NAME_SIZE 16
#else
#define RETAIL_NAME_SIZE 32
#endif

typedef struct {
    u8 name[RETAIL_NAME_SIZE];

    u8 level;
    u8 speed;
    u8 luck;
    u8 evade;
    u8 strength;
    u8 defense;
    u8 magic;
    u8 magicDef;
    u8 affinityIds[8];   // which element or status bit (0-63, 0xFF empty)
    u8 affinityTypes[8]; // 4 = half, 5 = nullify, 6 = absorb
    u8 actionAnimeIdx[16];
    u16 attackID[16];
    u16 cameraMovementIDs[16];
    u8 dropItemRates[4];
    u16 dropItemIDs[4];
    u16 manipAttackIDs[3];
    u16 silenceFlags; // bit 0: the AI script still runs under Silence
    u16 mp;
    u16 ap;
    u16 morphItem;
    u8 backAttackMultiplier;
    u8 pad0;
    u32 hp;
    u32 exp;
    u32 gil;
    u32 statusImmunities;
    u32 pad1;
} RetailSceneEnemy;

typedef struct {
    BattleTurnWork turn[NUM_BATTLE_ACTOR];
    BattlePartyWork party[NUM_PARTY];
    BattleUnitAttackSetup setup[NUM_PARTY];
    RetailSceneEnemy enemy[NUM_ENEMY_TYPES];
    AttackData attacks[0x20];
    u16 attackIDs[0x20];
    u8 attackNames[0x20][RETAIL_NAME_SIZE];

    BattleActionEntry currentAction;
    BattleActionEntry actionQueue[64];
    BattleActionEntry subActionSlots[10];
    BattleActionEntry postExecAction[2];
    u8 nextOrderToExecute[7];
    u8 nextOrderToAssign[7];
    u8 pad0[2];
    FormationAIScripts formationAI;
    u8 aiScriptBuffer[0x1000];
    u16 configFlags;
    u16 battleSpeed;
    u16 avgPartyDexterity;
    u16 atbWaitMode;
    u16 activeUnitCmdMask;
    u16 escapeHoldTicks;
    u16 escapeTicks;
    u16 escapeCounter1;
    u16 escapeSubCounter;
    u16 escapeCounter2;
    u16 isQueueExecuting;
    u16 currentQueuePriority;
    u16 activeScriptMask;
    u16 lucky7777StringID;
    u16 lucky7777ActionParam;
    u16 turnReadyUnitMask;
    u16 disabledUnitMask;
    u16 imprisonedType;
    u16 encounterType;
    u16 manipulatedUnitMask;
    u16 escapedUnitMask; // left the battle alive
    u16 petrifiedMask;
    u16 frameRnd; // Random u16 roll every frame, used for steal and escape
    u16 reviveMask;
    u8 enemyTypeCount[NUM_ENEMY_TYPES];
    u8 pad1;
    u16 attackerUnitMask;
    u16 postExecContext[2]; // materiaEffects | quadraLevel << 8 of postExecAction
    s16 pendingActionPriority;
    u16 ejectedUnitMask; // removed by an attack, no reaction or KO script
    u16 lucky7777Count;
} RetailBattleWork;

extern RetailBattleWork g_RetailBattleWork;
#define g_BattleWork g_RetailBattleWork

#endif
