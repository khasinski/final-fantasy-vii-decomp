//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of the trail of rings: how many there are
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[4];
    s16 scale;
    s16 pad1E;
} MagicBlowEffect;

extern MagicBlowEffect g_BattleEffectSlots[];
// Scratchpad work area
typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicWork;

typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} MagicSmokeWork;

extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicBurst;
extern MagicWork* g_MagicBurstWork;
extern ModelRenderDesc g_MagicRing;
extern MagicWork* g_MagicRingWork;
extern SpriteRenderDesc g_MagicSmoke;
extern MagicSmokeWork* g_MagicSmokeWork;
extern SpriteAnim g_MagicSmokeFrames;

void MagicDrawBurst(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    s32 size;

    if (effect->frame >= 0) {
        if (effect->frame >= 15) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicBurst.color = (effect->frame << 12) / 15;
    }
    if (effect->frame < 15) {
        size = (((effect->frame << 12) / 15) << 9) >> 12;
    }
    RotMatrixYXZ(&effect->rotation, &g_MagicBurstWork->matrix);
    g_MagicBurstWork->matrix.t[0] = effect->pos.vx;
    g_MagicBurstWork->matrix.t[1] = effect->pos.vy;
    g_MagicBurstWork->matrix.t[2] = effect->pos.vz;
    g_MagicBurstWork->scale.vx = g_MagicBurstWork->scale.vy = g_MagicBurstWork->scale.vz = size;
    ScaleMatrix(&g_MagicBurstWork->matrix, &g_MagicBurstWork->scale);
    CompMatrix(&g_MagicView, &g_MagicBurstWork->matrix, &g_MagicBurstWork->matrix);
    SetRotMatrix(&g_MagicBurstWork->matrix);
    SetTransMatrix(&g_MagicBurstWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->rotation.vz += 32;
    }
}

void MagicDrawRing(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    s32 size;
    s32 level;
    s32 i;

    if (effect->frame >= 0) {
        if (effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicRing.color = level = (effect->frame << 12) / 10;
    }
    if (effect->frame < 10) {
        level = (effect->frame << 12) / 10;
        for (i = 0; i < 2; i++) {
            level = rsin(level / 4);
        }
        size = (effect->scale * level) >> 12;
    }
    RotMatrixYXZ(&effect->rotation, &g_MagicRingWork->matrix);
    g_MagicRingWork->matrix.t[0] = effect->pos.vx;
    g_MagicRingWork->matrix.t[1] = effect->pos.vy;
    g_MagicRingWork->matrix.t[2] = effect->pos.vz;
    g_MagicRingWork->scale.vx = g_MagicRingWork->scale.vy = g_MagicRingWork->scale.vz = size;
    ScaleMatrix(&g_MagicRingWork->matrix, &g_MagicRingWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRingWork->matrix, &g_MagicRingWork->matrix);
    SetRotMatrix(&g_MagicRingWork->matrix);
    SetTransMatrix(&g_MagicRingWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Three rings in a row, one every third frame.
void MagicUpdateRings(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % 3 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = 0;
        child->pos.vy = -500;
        child->pos.vz = -(effect->startFrame * 300) - 500;
        child->rotation.vx = child->rotation.vy = child->rotation.vz = 0;
        child->scale = 0x200;
        if (++effect->startFrame > 2) {
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}

void MagicDrawSmoke(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;

    g_MagicSmokeWork->rotation.vx = effect->rotation.vx;
    g_MagicSmokeWork->rotation.vy = 0;
    g_MagicSmokeWork->rotation.vz = 0;
    RotMatrixYXZ(&g_MagicSmokeWork->rotation, &g_MagicSmokeWork->matrix);
    RotMatrixZ(effect->rotation.vz, &g_MagicSmokeWork->matrix);
    g_MagicSmokeWork->matrix.t[0] = effect->pos.vx;
    g_MagicSmokeWork->matrix.t[1] = effect->pos.vy;
    g_MagicSmokeWork->matrix.t[2] = effect->pos.vz;
    g_MagicSmokeWork->scale.vx = g_MagicSmokeWork->scale.vy = g_MagicSmokeWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicSmokeWork->matrix, &g_MagicSmokeWork->scale);
    CompMatrix(&g_MagicView, &g_MagicSmokeWork->matrix, &g_MagicSmokeWork->matrix);
    SetRotMatrix(&g_MagicSmokeWork->matrix);
    SetTransMatrix(&g_MagicSmokeWork->matrix);
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicSmokeFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

