//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    s16 pad1C[2];
} Vahamut0BeamEffect;

extern Vahamut0BeamEffect g_BattleEffectSlots[];

// A streak that flies out of the burst, slows down and gets shorter.
void MagicUpdateBeam(void) {
    Vahamut0BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 t = (slot->frame << 12) / 10;
    s32 way = 0x12FF - MagicEaseZero(t, 0);

    RotMatrixYXZ(&slot->rot, &g_MagicBeamWork->mat);
    g_MagicBeamWork->mat.t[0] = slot->pos.vx + ((slot->vel.vx * way) >> 12);
    g_MagicBeamWork->mat.t[1] = slot->pos.vy + ((slot->vel.vy * way) >> 12);
    g_MagicBeamWork->mat.t[2] = slot->pos.vz + ((slot->vel.vz * way) >> 12);
    g_MagicBeamWork->scale.vx = g_MagicBeamWork->scale.vz = 0x400;
    g_MagicBeamWork->scale.vy = ((0x1000 - t) * 0x5000) >> 12;
    ScaleMatrix(&g_MagicBeamWork->mat, &g_MagicBeamWork->scale);
    CompMatrix(&g_MagicView, &g_MagicBeamWork->mat, &g_MagicBeamWork->mat);
    SetRotMatrix(&g_MagicBeamWork->mat);
    SetTransMatrix(&g_MagicBeamWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBeamModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 10) {
            slot->state = -1;
        }
    }
}

// Starts eight streaks per frame, all across the line of sight. The budget is in 1/256 streaks.
void MagicSpawnBeams(void) {
    Vahamut0BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0BeamEffect* child;
    s32 budget;
    s32 angle;
    s32 speed;

    if (!g_BattlePaused) {
        budget = 0x800;
        budget += (budget * slot->frame) & 0xFF;
        while (budget >= 0x100) {
            budget -= 0x100;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeam)];
            child->rot.vx = 0;
            child->rot.vy = 0;
            angle = rand() & 0xFFF;
            child->rot.vz = angle;
            speed = rand() % 600 + 1400;
            child->vel.vx = (speed * rsin(angle)) >> 12;
            child->vel.vy = (-speed * rcos(angle)) >> 12;
            child->vel.vz = 0;
            child->pos.vx = 0;
            child->pos.vy = -10000;
            child->pos.vz = -10000;
        }
        slot->frame++;
        if (slot->frame >= 35) {
            slot->state = -1;
        }
    }
}
