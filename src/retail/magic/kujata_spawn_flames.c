//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

// A flame that jumps three times, first in its own direction, then half and at last straight to where the summon will
// appear, with a trail of smoke.
void MagicUpdateFlame(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    s32 t;
    s32 dist;

    if (!g_BattlePaused) {
        s32 step = slot->frame % 12;

        if (step == 0) {
            if (slot->state >= 3) {
                slot->state = EFFECT_DONE;
                return;
            }
            t = slot->state * 0x1000;
            t /= 2; // straight to the goal at the third jump
            g_MagicFlameWork->toCenter.vx = -slot->pos.vx;
            g_MagicFlameWork->toCenter.vy = 0;
            g_MagicFlameWork->toCenter.vz = KUJATA_SUMMON_Z - slot->pos.vz;
            dist = SquareRoot0(VectorNormalS(&g_MagicFlameWork->toCenter, &g_MagicFlameWork->dir));
            dist = (dist * (0x2000 - t)) >> 12;
            slot->rot.vx = (slot->rot.vx * (FP12_ONE - t) + g_MagicFlameWork->dir.vx * t) >> 12;
            slot->rot.vy = (slot->rot.vy * (FP12_ONE - t) + g_MagicFlameWork->dir.vy * t) >> 12;
            slot->rot.vz = (slot->rot.vz * (FP12_ONE - t) + g_MagicFlameWork->dir.vz * t) >> 12;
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
    MagicSetSpriteMatrix(&slot->pos, 0x2800, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlame, g_CurrentDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicSpawnFlames(void) {
    KujataEffect* slot = CURRENT_EFFECT;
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
            slot->state = EFFECT_DONE;
        }
    }
}
