//! PSYQ=3.3 CC1=2.6.3
#include "dive.h"

#define HIT_COUNT 6

extern s16 g_MagicHits;
extern s16 g_MagicHitFrames[HIT_COUNT];
extern u8 g_BattleTargetSlots[];

// Sends the caster down on one target after another, each time from 3500 outside of its radius, and puts it back at
// the end.
void MagicUpdateDives(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;
    MagicDiveEffect* dive;
    SVECTOR pos;
    SVECTOR unused[3]; // the original reserves this space
    SVECTOR* root;
    s32 hit;
    s32 target;
    s16 angle;
    s16 distance;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 54) {
        BattlePlaySoundAtActor(0x30, effect->caster, 0);
    }
    if (g_MagicHits < HIT_COUNT && effect->frame == g_MagicHitFrames[g_MagicHits]) {
        dive = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDive)];
        dive->caster = effect->caster;
        hit = g_MagicHits;
        target = g_BattleTargetSlots[hit];
        dive->hit = hit;
        dive->target = target;
        root = &g_BattleModels->rootTrans; // of the first model, the target is added below
        // Runs once: the original stores the target of the dive before it computes the offset of the model, and without
        // the block the compiler puts that store after it.
        do {
            root = (SVECTOR*)((u8*)root + target * sizeof(BattleModel));
            pos.vx = root->vx;
            pos.vy = root->vy;
            pos.vz = root->vz;
            dive->yaw = angle = ratan2(pos.vx - effect->pos.vx, pos.vz - effect->pos.vz) + 0x800;
            distance = g_BattleModels[target].collisionRadius + 3500;
            pos.vx += (rsin(angle) * distance) >> 12;
            dive->pos.vx = pos.vx;
            dive->pos.vy = 0;
            pos.vz += (rcos(angle) * distance) >> 12;
            dive->pos.vz = pos.vz;
            g_MagicHits++;
        } while (0);
    }
    if (++effect->frame == 240) {
        g_BattleModels[effect->caster].rootTrans.vx = effect->pos.vx;
        g_BattleModels[effect->caster].rootTrans.vy = effect->pos.vy;
        g_BattleModels[effect->caster].rootTrans.vz = effect->pos.vz;
        g_BattleModels[effect->caster].rootRot.vy = effect->yaw;
        effect->startFrame = EFFECT_DONE;
    }
}
