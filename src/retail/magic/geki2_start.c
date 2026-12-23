//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern MagicQuakeEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
extern SpriteRenderDesc g_MagicStone;
extern VECTOR g_MagicShockScale;
extern SVECTOR g_MagicShockRotation;
extern ModelRenderDesc g_MagicShock;
extern s16 g_MagicRingScales[8];
extern s16 g_MagicRingHeights[8];
extern s16 g_MagicTargets;
extern void* g_BattlePrim;

void MagicDrawDome(void);
void MagicDrawDust(void);
void MagicDrawSpark(void);
void MagicDrawColumn(void);
void MagicDrawRing(void);
void MagicDrawCrack(void);
void MagicDrawImpactExact(void);

// Stays on when the attack is over: it has a slot of the other list.
void MagicDrawStone(void) {
    MagicQuakeEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicStone.frameIndex = effect->kind;
    g_MagicStone.color.r = g_MagicStone.color.g = g_MagicStone.color.b = (rcos(effect->frame << 6) * 128) >> 12;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicStone, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vy -= 300;
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShock(void) {
    MATRIX view;
    MATRIX matrix;
    MagicQuakeEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicShockRotation, &matrix);
    g_MagicShockScale.vx = g_MagicShockScale.vz = effect->frame * 400 + 0x800;
    g_MagicShockScale.vy = ((rcos(effect->frame * 68) * 0x400) >> 12) + 0x400;
    ScaleMatrix(&matrix, &g_MagicShockScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicShock.color = (rcos(effect->frame * 68) * 128) >> 12;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShock, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateQuake(void) {
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    MagicQuakeEffect* child;
    SVECTOR unused[6];
    s16 radius;
    s16 angle;
    s16 i;
    s16 j;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 5) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrack)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = 0;
        for (i = 0; i < 7; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            child->pos.vx = 0;
            child->pos.vy = g_MagicRingHeights[i];
            child->pos.vz = 0;
            child->scale = g_MagicRingScales[i];
            child->speed = g_MagicRingScales[i] / 3;
        }
    }
    if ((u16)effect->frame >= 5 && (u16)effect->frame < 20 && effect->frame % 3 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawColumn)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = 0;
    }
    if ((u16)effect->frame >= 5 && (u16)effect->frame < 20) {
        radius = effect->frame * 360;
        for (i = 0; i < 2; i++) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawStone)];
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
            child->kind = rand() % 6;
        }
        for (i = 0; i < 8; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
            child->velocity.vx = 0;
            child->velocity.vy = -200;
            child->velocity.vz = 0;
        }
    }
    if (effect->frame == 25) {
        BattlePlaySoundAtActor(0xFA, -1, 0x40);
    }
    if (effect->frame >= 25 && effect->frame < 29 && effect->frame % 2 == 0) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShock)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vy = 0;
            }
        }
    }
    if (effect->frame >= 26 && effect->frame < 30) {
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 2; j++) {
                if ((g_MagicTargets >> i) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    child->pos.vx += -600 + rand() % 1200;
                    child->pos.vy += -600 + rand() % 1200;
                    child->pos.vz += -600 + rand() % 1200;
                }
            }
        }
    }
    if (effect->frame >= 26 && effect->frame < 37) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                for (j = 0; j < 2; j++) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    child->speed = rand() % 200 + 500;
                    child->pos.vy = -child->speed - 200;
                    child->angle = 320;
                    child->velocity.vx = 0;
                    child->velocity.vy = rand();
                    child->velocity.vz = 0;
                }
            }
        }
    }
    if (effect->frame == 26) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame < 48) {
        g_BattleCameraTarget.vy += 32 - effect->frame % 2 * 64;
    }
    if (effect->frame == 39) {
        BattleFixedPointRampUpdateInit(0, 16);
    }
    if (++effect->frame == 55) {
        effect->startFrame = EFFECT_DONE;
    }
}
