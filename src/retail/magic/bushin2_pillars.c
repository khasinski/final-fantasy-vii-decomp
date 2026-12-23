//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 scale;
    s16 pad1A[3];
} Bushin2PillarEffect;

extern Bushin2PillarEffect g_BattleEffectSlots[];

void MagicDrawBushinPillar(void) {
    Bushin2PillarEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    g_MagicPillarRot.vy = slot->frame * 128;
    RotMatrix(&g_MagicPillarRot, &local);
    g_MagicPillarScale.vx = g_MagicPillarScale.vz = 0x6000;
    ScaleMatrix(&local, &g_MagicPillarScale);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    MagicDrawVortex(g_MagicPillarAlpha);

    g_MagicPillarRot.vy = slot->frame * 196;
    RotMatrix(&g_MagicPillarRot, &local);
    g_MagicPillarScale.vx = g_MagicPillarScale.vz = 0x7000;
    ScaleMatrix(&local, &g_MagicPillarScale);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    MagicDrawVortex(g_MagicPillarAlpha);

    if (!g_BattlePaused) {
        if (slot->frame < 20) {
            g_MagicPillarScale.vy += (20 - slot->frame) * 100;
        }
        if (slot->frame < 48) {
            MagicSpawnBushinSparks(&slot->pos, 600, -100, 4);
        }
        if (slot->frame >= 52) {
            g_MagicPillarAlpha -= 16;
        }
        if (++slot->frame == 60) {
            slot->state = -1;
        }
    }
}

void MagicDrawBushinWaveA(void) {
    Bushin2PillarEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    g_MagicWaveRotA.vy = slot->frame * 128;
    RotMatrix(&g_MagicWaveRotA, &local);
    g_MagicWaveScaleA.vx = g_MagicWaveScaleA.vz = (rsin(slot->frame << 6) * 0x7F00) >> 12;
    ScaleMatrix(&local, &g_MagicWaveScaleA);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicWaveModelA.color = (rsin(slot->frame << 7) * 0x80) >> 12;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWaveModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        MagicSpawnBushinSparks(&slot->pos, 600, -100, 1);
        if (++slot->frame == 16) {
            slot->state = -1;
        }
    }
}

void MagicDrawBushinWaveB(void) {
    Bushin2PillarEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    g_MagicWaveRotB.vy = slot->frame * 128;
    RotMatrix(&g_MagicWaveRotB, &local);
    g_MagicWaveScaleB.vx = g_MagicWaveScaleB.vz = (rsin(slot->frame << 6) * slot->scale) >> 12;
    ScaleMatrix(&local, &g_MagicWaveScaleB);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicWaveModelB.color = slot->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWaveModelB, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++slot->frame == 16) {
            slot->state = -1;
        }
    }
}
