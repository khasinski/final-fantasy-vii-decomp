//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

extern KujataEffect g_BattleEffectSlots[];

// A flame that jumps three times, each time more towards the centre, with a trail of smoke.
void MagicUpdateFlame(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 t;
    s32 dist;

    if (!g_BattlePaused) {
        s32 step = (s16)(slot->frame % 12);
        SVECTOR unused; // of the original stack frame

        if (step == 0) {
            if (slot->state >= 3) {
                slot->state = -1;
                return;
            }
            t = slot->state << 11;
            g_MagicFlameWork->toCenter.vx = -slot->pos.vx;
            g_MagicFlameWork->toCenter.vy = 0;
            g_MagicFlameWork->toCenter.vz = -5000 - slot->pos.vz;
            dist = SquareRoot0(VectorNormalS(&g_MagicFlameWork->toCenter, &g_MagicFlameWork->dir));
            dist = (dist * (0x2000 - t)) >> 12;
            slot->rot.vx = (slot->rot.vx * (0x1000 - t) + g_MagicFlameWork->dir.vx * t) >> 12;
            slot->rot.vy = (slot->rot.vy * (0x1000 - t) + g_MagicFlameWork->dir.vy * t) >> 12;
            slot->rot.vz = (slot->rot.vz * (0x1000 - t) + g_MagicFlameWork->dir.vz * t) >> 12;
            t = 0x1000 / (3 - slot->state);
            slot->speed = (dist * t / 10) >> 12;
            slot->scale = rand() % 1000 + 2000;
            slot->state++;
        }
        if (step < 10) {
            t = (step << 12) / 10;
            slot->pos.vx += (slot->rot.vx * slot->speed) >> 12;
            slot->pos.vy = (-slot->scale * rsin(t / 2)) >> 12;
            slot->pos.vz += (slot->rot.vz * slot->speed) >> 12;
        } else {
            slot->pos.vy = 0;
        }
        MagicSpawnSmoke(&slot->pos);
    }
    MagicSetBillboardAt(&slot->pos, 0x2800, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicSpawnKujataFlames(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataEffect* child;
    s32 angle;

    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFlame)];
        child->state = 0;
        child->pos.vx = child->pos.vy = child->pos.vz = 0;
        angle = rand() & 0xFFF;
        child->rot.vx = rsin(angle);
        child->rot.vy = 0;
        child->rot.vz = rcos(angle);
        slot->frame++;
        if (slot->frame >= 10) {
            slot->state = -1;
        }
    }
}
