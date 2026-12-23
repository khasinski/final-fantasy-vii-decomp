//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 scale;
    s16 pad1A[3];
} Bushin2PillarEffect;

extern Bushin2PillarEffect g_BattleEffectSlots[];

void MagicDrawBushinPillar(void) {
    Bushin2PillarEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    g_MagicPillarRot.vy = effect->frame * 128;
    RotMatrix(&g_MagicPillarRot, &local);
    g_MagicPillarScale.vx = g_MagicPillarScale.vz = 0x6000;
    ScaleMatrix(&local, &g_MagicPillarScale);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    MagicDrawVortex(g_MagicPillarAlpha);

    g_MagicPillarRot.vy = effect->frame * 196;
    RotMatrix(&g_MagicPillarRot, &local);
    g_MagicPillarScale.vx = g_MagicPillarScale.vz = 0x7000;
    ScaleMatrix(&local, &g_MagicPillarScale);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    MagicDrawVortex(g_MagicPillarAlpha);

    if (!g_BattlePaused) {
        if (effect->frame < 20) {
            g_MagicPillarScale.vy += (20 - effect->frame) * 100;
        }
        if (effect->frame < 48) {
            MagicSpawnBushinSparks(&effect->pos, 600, -100, 4);
        }
        if (effect->frame >= 52) {
            g_MagicPillarAlpha -= 16;
        }
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBushinWaveA(void) {
    Bushin2PillarEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    g_MagicWaveRotA.vy = effect->frame * 128;
    RotMatrix(&g_MagicWaveRotA, &local);
    g_MagicWaveScaleA.vx = g_MagicWaveScaleA.vz = (rsin(effect->frame << 6) * 0x7F00) >> 12;
    ScaleMatrix(&local, &g_MagicWaveScaleA);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicWaveModelA.color = (rsin(effect->frame << 7) * 0x80) >> 12;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWaveModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        MagicSpawnBushinSparks(&effect->pos, 600, -100, 1);
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBushinWaveB(void) {
    Bushin2PillarEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    g_MagicWaveRotB.vy = effect->frame * 128;
    RotMatrix(&g_MagicWaveRotB, &local);
    g_MagicWaveScaleB.vx = g_MagicWaveScaleB.vz = (rsin(effect->frame << 6) * effect->scale) >> 12;
    ScaleMatrix(&local, &g_MagicWaveScaleB);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicWaveModelB.color = effect->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWaveModelB, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
