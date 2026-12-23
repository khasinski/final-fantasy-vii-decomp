//! PSYQ=3.3 CC1=2.6.3

#include "tornado.h"

extern u8 g_MagicPages[2][MAGIC_PAGE_SIZE];

MagicTrail* MagicNewRibbon(void) {
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicRibbons[i].state == EFFECT_DONE) {
            g_MagicRibbons[i].state = 0;
            g_MagicRibbons[i].frame = 0;
            g_MagicRibbons[i].head = 0;
            return &g_MagicRibbons[i];
        }
    }
    return NULL;
}

void MagicDrawSparks(void) {
    MagicTornadoEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 count = 0;
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicSparks[i].state != EFFECT_DONE) {
            MagicDrawSpark(&g_MagicSparks[i]);
            count++;
        }
    }
    if (effect->startFrame == 1 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawRibbons(void) {
    MagicTornadoEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 count = 0;
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicRibbons[i].state != EFFECT_DONE) {
            MagicDrawRibbon(&g_MagicRibbons[i]);
            count++;
        }
    }
    if (effect->startFrame == 1 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        g_MagicRibbonFrame++;
    }
}

// The funnel widens for 15 frames, then keeps growing while it fades.
void MagicDrawFunnel(void) {
    MATRIX* matrix = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    MagicTornadoEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;

    if (frame < 15) {
        g_MagicFunnel.color = frame * 128 / 15;
        scale->vx = scale->vz = frame * 0x1500 / 15;
        scale->vy = 0x1500;
    } else {
        frame -= 15;
        if (frame < 0) {
            g_MagicFunnel.color = 128;
            scale->vy = scale->vx = scale->vz = 0x1500;
        } else if (frame < 30) {
            g_MagicFunnel.color = -(frame * 128) / 30 + 128;
            scale->vy = scale->vx = scale->vz = frame * 0x1000 / 30 + 0x1500;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    RotMatrixYXZ(&g_MagicFunnelRotation, matrix);
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = 0;
    matrix->t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicFunnel.model = g_MagicFunnelModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFunnel, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicFunnel.model = g_MagicFunnelGlowModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFunnel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        g_MagicFunnelRotation.vy += 0x80;
        effect->frame++;
    }
}

// Darken the stage, feed the spiral for thirty frames, then let it fade.
void MagicUpdateTornado(void) {
    MagicTornadoEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicTrail* trail;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 4) {
        g_MagicSparkTask = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)];
        g_MagicSparkTask->startFrame = 0;
        g_MagicRibbonTask = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRibbons)];
        g_MagicRibbonTask->startFrame = 0;
        g_MagicFunnelTask = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFunnel)];
        g_MagicFunnelTask->pos = g_MagicCenter;
    }
    if (effect->frame == 34) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 0) {
        BattleFixedPointRampUpdateInit(0x400, 4);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0;
    }
    frame = effect->frame - 4;
    if (frame >= 0) {
        if (frame < 30) {
            if (frame % 5 == 0) {
                trail = MagicNewRibbon();
                if (trail != NULL) {
                    trail->radius = rand() % 1000 + 5000;
                    trail->height = 0;
                    trail->angle = rand() & 0xFFF;
                }
            }
            trail = MagicNewSpark();
            if (trail != NULL) {
                trail->radius = rand() % 1000 + 5000;
                trail->height = 0;
                trail->angle = rand() & 0xFFF;
                trail->state = 0;
            }
        } else {
            frame -= 30;
            if (frame < 15) {
                g_MagicLevel = -(frame * 0x1000) / 15 + 0x1000;
            } else {
                g_MagicSparkTask->startFrame = EFFECT_DONE;
                g_MagicRibbonTask->startFrame = EFFECT_DONE;
            }
        }
    }
    if (effect->frame == 49) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicTornadoEffect* effect;
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        g_MagicSparks[i].state = EFFECT_DONE;
    }
    for (i = 0; i < TRAIL_COUNT; i++) {
        g_MagicRibbons[i].state = EFFECT_DONE;
    }
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicCenter);
    g_MagicCenter.vy = 0;
    g_MagicLevel = 0x1000;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTornado)];
    effect->target = target;
    effect->caster = caster;
    BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicCenter), 0x4E);
}

void MagicFlipPage(void) {
    MagicTornadoEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
}
