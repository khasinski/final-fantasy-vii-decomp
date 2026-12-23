//! PSYQ=3.3 CC1=2.6.3
#include "harrier.h"

extern s16 g_MagicBurstAngle;
extern u8 g_BattleHitActor;

// Three spinning streams of shots fly to the target, which bursts into sparks and smoke.
void MagicUpdateShots(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;
    MagicShotEffect* child;
    SVECTOR unused; // the original reserves this space
    SVECTOR offset;
    SVECTOR velocity;
    SVECTOR muzzle;
    MATRIX unused2; // the original reserves this space
    s32 flag;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        muzzle.vx = 0;
        muzzle.vy = 0;
        muzzle.vz = 200;
        g_MagicShotBasis.t[0] = effect->pos.vx;
        g_MagicShotBasis.t[1] = effect->pos.vy;
        g_MagicShotBasis.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicShotBasis);
        SetTransMatrix(&g_MagicShotBasis);
        RotTransSV(&muzzle, &effect->pos, &flag);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMuzzle)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame < 15) {
        g_MagicShotBasis.t[0] = effect->pos.vx;
        g_MagicShotBasis.t[1] = effect->pos.vy;
        g_MagicShotBasis.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicShotBasis);
        SetTransMatrix(&g_MagicShotBasis);
        velocity.vx = (effect->velocity.vx - effect->pos.vx) / SHOT_FRAMES;
        velocity.vy = (effect->velocity.vy - effect->pos.vy) / SHOT_FRAMES;
        velocity.vz = (effect->velocity.vz - effect->pos.vz) / SHOT_FRAMES;
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShot)];
            offset.vx = rcos((effect->frame << 9) + i * 0x555) >> 5;
            offset.vy = rsin((effect->frame << 9) + i * 0x555) >> 5;
            offset.vz = rand() % 100 - 50;
            RotTransSV(&offset, &child->pos, &flag);
            child->velocity.vx = velocity.vx;
            child->velocity.vy = velocity.vy;
            child->velocity.vz = velocity.vz;
        }
    }
    if (effect->frame >= 5 && effect->frame < 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 800 - 400;
        child->pos.vy += rand() % 800 - 400;
        child->pos.vz += rand() % 800 - 400;
        child->kind = 1;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 800 - 400;
        child->pos.vy += rand() % 800 - 400;
        child->pos.vz += rand() % 800 - 400;
        child->kind = 2;
    }
    if (effect->frame >= 16 && effect->frame < 19) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 800 - 400;
            child->pos.vy += rand() % 800 - 400;
            child->pos.vz += rand() % 800 - 400;
            g_MagicBurstAngle = rand() % 4096;
            child->velocity.vx = rcos(g_MagicBurstAngle) * 50 >> 12;
            child->velocity.vz = rsin(g_MagicBurstAngle) * 50 >> 12;
            child->velocity.vy = -rand() % 100;
            child->kind = 0;
        }
    }
    if (effect->frame == 15) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == 40) {
        effect->startFrame = EFFECT_DONE;
    }
}
