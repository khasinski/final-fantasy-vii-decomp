//! PSYQ=3.3 CC1=2.6.3
#include "hiwind.h"

extern u8 g_BattleTargetSlots[];
extern s16 g_MagicHits;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetPos;
extern s8 g_BattleMenuLocked;

// Two passes of the airship: bombs for each, the hits while they land, then the last charge.
void MagicUpdateRaid(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* child;
    MagicHitEvent* event;
    s32 slot;
    s16 hit;
    SVECTOR unused;
    SVECTOR goal;
    SVECTOR unused2[4];
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 53) {
        PLAY_SOUND(0x29, 0x21B);
    }
    if (effect->frame == 69 || effect->frame == 111) {
        PLAY_SOUND(0x28, 0x223);
    }
    if (((effect->frame >= 60 && effect->frame < 90) || (effect->frame >= 102 && effect->frame < 132)) &&
        (s16)(effect->frame % 3) != 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBomb)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        angle = rand() % 4096;
        child->pos.vx += (rsin(angle) * 1000) >> 12;
        child->pos.vz += (rcos(angle) * 1000) >> 12;
        goal.vx = g_MagicTargetPos.vx;
        goal.vy = g_MagicTargetPos.vy;
        goal.vz = g_MagicTargetPos.vz;
        if (rand() % 3 == 0) {
            angle = rand() % 4096;
            goal.vx += (rsin(angle) * 4000) >> 12;
            goal.vz += (rcos(angle) * 4000) >> 12;
        } else {
            goal.vx += rand() % 3000 - 1500;
            goal.vz += rand() % 3000 - 1500;
        }
        child->velocity.vx = (goal.vx - child->pos.vx) / BOMB_FRAMES;
        child->velocity.vy = 600;
        child->velocity.vz = (goal.vz - child->pos.vz) / BOMB_FRAMES;
    }
    if (((effect->frame >= 69 && effect->frame < 96) || (effect->frame >= 111 && effect->frame < 138)) &&
        (s16)(effect->frame % 3) == 0) {
        event = (MagicHitEvent*)BattleEventQueuePush(10);
        hit = g_MagicHits;
        slot = hit;
        slot = g_BattleTargetSlots[slot];
        event->hit = hit;
        g_MagicHits++;
        event->slot = slot;
    }
    if (effect->frame == 140) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = g_MagicTargetPos.vx;
        child->pos.vy = g_MagicTargetPos.vy;
        child->pos.vz = g_MagicTargetPos.vz;
        BattleEffectRegister(MagicDrawFlash);
        BattleEffectRegister(MagicSpawnFlames);
        PLAY_SOUND(0x28, 0x7C);
    }
    if (effect->frame == 140) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == RAID_FRAMES) {
        g_BattleMenuLocked = 0;
        effect->startFrame = EFFECT_DONE;
    }
}
