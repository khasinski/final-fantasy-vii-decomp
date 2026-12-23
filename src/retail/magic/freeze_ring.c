//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// Scratchpad work area
#define SCRATCH_MATRIX ((MATRIX*)0x1F800000)

typedef struct {
    s16 startFrame; // of a flake: when it was made
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicFreezeEffect;

extern MagicFreezeEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicCenter;
extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim g_MagicPuffFrames;
extern ModelRenderDesc g_MagicWave;
extern MATRIX g_MagicWaveMatrix;
extern ModelRenderDesc g_MagicPillar;
extern MATRIX g_MagicPillarMatrix;
extern ModelRenderDesc g_MagicRing;
extern MATRIX g_MagicRingMatrix;

void MagicDrawWave(void) {
    MATRIX* matrix = SCRATCH_MATRIX;
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 10) {
        g_MagicWave.color = 0;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicWave.color = (frame << 12) / 5;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    g_MagicWaveMatrix.m[0][0] = g_MagicWaveMatrix.m[2][2] = effect->frame * 256 + 0x100;
    g_MagicWaveMatrix.m[1][1] = effect->frame * 0x700 / 15 + 0x100;
    g_MagicWaveMatrix.t[0] = effect->pos.vx;
    g_MagicWaveMatrix.t[1] = effect->pos.vy;
    g_MagicWaveMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicWaveMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicSpawnWaves(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicFreezeEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % 5 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = 0;
        child->pos.vz = g_MagicCenter.vz;
    }
    if (++effect->frame >= 5) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawPillar(void) {
    MATRIX* matrix = SCRATCH_MATRIX;
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicPillar.flags = 0x80;
        g_MagicPillar.color = 0;
        g_MagicPillarMatrix.m[0][0] = g_MagicPillarMatrix.m[1][1] = g_MagicPillarMatrix.m[2][2] =
            effect->frame * 144 + 0x80;
    } else {
        frame -= 5;
        if (frame < 30) {
            g_MagicPillar.flags = 0x80;
            g_MagicPillar.color = 0;
            g_MagicPillarMatrix.m[0][0] = g_MagicPillarMatrix.m[1][1] = g_MagicPillarMatrix.m[2][2] = 0x350;
        } else {
            frame -= 30;
            if (frame < 15) {
                g_MagicPillar.flags = 0x88;
                g_MagicPillarMatrix.m[0][0] = g_MagicPillarMatrix.m[1][1] = g_MagicPillarMatrix.m[2][2] = 0x350;
                g_MagicPillar.color = (frame << 12) / 15;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicPillarMatrix.t[0] = effect->pos.vx;
    g_MagicPillarMatrix.t[1] = effect->pos.vy;
    g_MagicPillarMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicPillarMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawRing(void) {
    MATRIX* matrix = SCRATCH_MATRIX;
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 3) {
        g_MagicRing.color = 0;
    } else {
        frame -= 3;
        if (frame < 10) {
            g_MagicRing.color = (frame << 12) / 10;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    g_MagicRingMatrix.m[0][0] = g_MagicRingMatrix.m[2][2] = effect->scale;
    g_MagicRingMatrix.t[0] = effect->pos.vx;
    g_MagicRingMatrix.t[1] = effect->pos.vy;
    g_MagicRingMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicRingMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->scale += effect->growth;
        effect->growth = (effect->growth * 149) >> 8;
        effect->frame++;
    }
}

void MagicSpawnRings(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicFreezeEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % 3 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = -(rand() % 2180 + 320);
        child->pos.vz = effect->pos.vz;
        child->scale = rand() % 768 + 0x400;
        child->growth = rand() % 256 + 0x300;
    }
    if (++effect->frame >= 9) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawPuff(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (effect->frame >= (u8)g_MagicPuffFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Three puffs a frame that sink along the ice, and three that spread on the ground.
void MagicSpawnPuffs(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicFreezeEffect* child;
    s32 angle;
    s32 distance;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 3; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
        angle = rand() & 0xFFF;
        distance = rand() % 500 + 1000;
        child->pos.vx = effect->pos.vx + ((rsin(angle) * distance) >> 12);
        child->pos.vy = -(rand() % 2500 + 500);
        child->pos.vz = effect->pos.vz + ((rcos(angle) * distance) >> 12);
        child->velocity.vx = 0;
        child->velocity.vy = 50;
        child->velocity.vz = 0;
        child->scale = rand() % 10240 + 0x1000;
    }
    for (i = 0; i < 3; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
        angle = rand() & 0xFFF;
        distance = rand() % 500 + 1000;
        child->pos.vx = effect->pos.vx + ((rsin(angle) * distance) >> 12);
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz + ((rcos(angle) * distance) >> 12);
        child->velocity.vx = (rsin(angle) * 130) >> 12;
        child->velocity.vy = 0;
        child->velocity.vz = (rcos(angle) * 130) >> 12;
        child->scale = rand() % 10240 + 0x1000;
    }
    if (++effect->frame >= 40) {
        effect->startFrame = EFFECT_DONE;
    }
}
