//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SPARK_COUNT 200
#define DROP_COUNT 150
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 kind;
    s16 pad18[2];
    s16 pad1C[2];
} MagicDrop;


typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the attack: where the target is
    s16 angle;
    s16 pad16;
    s16 length;
    s16 growth;
    s16 pad1C[2];
} MagicBeamEffect;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;
extern s16 g_MagicDone;
extern s16 g_MagicFlashLevel;
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];
extern void* g_BattlePrim;

void MagicDrawDrop(void);
void MagicDrawRing(void);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);

void MagicUpdateAttack(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MagicBeamEffect* child;
    SVECTOR distance;
    s16 angle;
    s16 i;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashLevel, 0, g_MagicFlashLevel);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 16) {
        g_MagicFlashLevel += 4;
    }
    if (effect->frame >= 95) {
        g_MagicFlashLevel -= 4;
    }
    if (effect->frame == 0) {
        angle = ratan2(effect->rotation.vx - effect->pos.vx, effect->rotation.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->rotation.vx = (effect->rotation.vx - effect->pos.vx) / 20;
        child->rotation.vy = 0;
        child->rotation.vz = (effect->rotation.vz - effect->pos.vz) / 20;
        child->angle = angle;
        child->growth = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->rotation.vz = 0x400;
        child->rotation.vy = angle - 0x400;
        distance.vx = effect->rotation.vx - effect->pos.vx;
        distance.vz = effect->rotation.vz - effect->pos.vz;
        child->length =
            (s16)SquareRoot0(distance.vx * distance.vx + distance.vz * distance.vz) * 0x1500 / 2800;
        child->growth = 0;
    }
    if (effect->frame == 48) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
            }
        }
        BattlePlaySoundAtActor(0x19B, -1, 0x40);
    }
    if (effect->frame == 80) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 110) {
        g_MagicDone = 1;
        effect->startFrame = EFFECT_DONE;
    }
}

// Draws the drops until the flash is over.
void MagicUpdateDrops(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MagicDrop* drop = g_MagicDrops;

    for (g_MagicDropIndex = 0; g_MagicDropIndex < DROP_COUNT; g_MagicDropIndex++, drop++) {
        if (drop->state == 1) {
            MagicDrawDrop();
            if (drop->state == EFFECT_DONE) {
                drop->frame = 0;
                drop->state = 0;
            }
        }
    }
    if (g_MagicDone == 1) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicInitDrops(void) {
    MagicDrop* drop = g_MagicDrops;
    s16 i;

    for (i = 0; i < DROP_COUNT; i++) {
        drop->frame = 0;
        drop->state = 0;
        drop++;
    }
    BattleEffectRegister(MagicUpdateDrops);
}

// Returns an index, or beeps if there is none left.
s16 MagicAddDrop(void) {
    MagicDrop* drop = g_MagicDrops;
    s16 i;

    for (i = 0; i < DROP_COUNT; i++, drop++) {
        if (drop->state == 0) {
            drop->state = 1;
            return i;
        }
    }
    BattlePlaySoundAtActor(6, -1, 0x40);
}

void MagicStart(s32 targets, s32 caster) {
    MagicBeamEffect* effect;
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleEntityGetCenter(targets, &effect->rotation);
    for (i = 0; i < SPARK_COUNT; i++) {
        g_MagicSparks[i].active = 0;
    }
    MagicInitDrops();
    BattlePlaySoundAtActor(0x11F, caster, 0x40);
}
