#ifndef RETAIL_MAGIC_GARYU_H
#define RETAIL_MAGIC_GARYU_H

#include "effect.h"

// A light at the caster's weapon lets a tornado loose. It runs to the targets, lifts them and drops them again.

#define TARGET_COUNT 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[4];
    s16 index; // of dust: its size; of MagicWaitForFlag: the flag
    s16 pad1E;
} MagicTornadoEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angleX;
    s16 spinX;
    s16 angleZ;
    s16 spinZ;
    s16 size;
    s16 kind;
} MagicRockEffect;

// Throws out particles in a ring.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 speed;
    s16 speedRange;
    s16 particleSize;
    s16 pad12;
    s16 radius;
    s16 radiusRange;
    s16 frames;
    s16 count;
    s16 index;
    s16 pad1E;
} MagicBurstEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 pad10[2];
    s16 size;
    s16 growth;
    s16 pad18;
    s16 shrink;
    s16 pad1C[2];
} MagicFlashEffect;

// Lifts a target into the tornado and drops it again.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4;
    s16 speed; // later the height
    s16 pad8;
    s16 fall;
    s16 spin;
    s16 spinChange;
    s16 pad10[2];
    s16 slot;
    s16 delay;
    s16 ground;
    s16 killed;
    s16 wait;
    s16 pad1E;
} MagicLiftEffect;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 size;
} MagicTornadoParticle;

// The targets that share the place of another one move with it.
typedef struct {
    s16 delay; // -1 for the ones that follow
    s16 count;
    s32 slots[TARGET_COUNT];
} MagicLiftGroup;

#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])

#define TORNADO_CANCELLED 0x20000000
#define TORNADO_WAITING 0x40000000 // after the first hit, until the second part of the attack starts
#define TORNADO_DONE 0x80000000
#define WEAPON_LENGTH 555

#define SMOKE_COUNT 140
#define WEAPON_MATRIX(slot) (&g_BattleWeaponModels[slot].bones[0].m)

extern MagicTornadoEffect g_BattleEffectSlots[];
extern MagicTornadoEffect g_BattleDetachedSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern s32 g_MagicTornadoFlags;
extern SVECTOR g_MagicCasterPos;  // pad: the caster's radius
extern SVECTOR g_MagicTornadoPos; // pad: its radius
extern SVECTOR g_MagicSavedTrans[TARGET_COUNT];
extern SVECTOR g_MagicSavedRot[TARGET_COUNT];
extern u8 g_MagicSavedFlags[TARGET_COUNT];
extern MagicLiftGroup g_MagicLiftGroups[TARGET_COUNT];
extern u8* g_MagicPages; // two pages, allocated by the start of the effect
extern s32* g_MagicPageTask;

#define FLASH_FRAMES 4
extern s32 g_MagicFlashScales[FLASH_FRAMES];

#define ROCK_KINDS 3
extern s32* g_MagicRockModels[ROCK_KINDS];

void MagicGetBonePoint(MATRIX* bone, SVECTOR* point, SVECTOR* out);
void MagicUpdateTornado(void);
void MagicDrawSmoke(void);
void MagicLiftTarget(void);
void MagicDrawFlash(void);
void MagicDrawCharge(void);

#endif
