//! PSYQ=3.3 CC1=2.6.3
#include "hyper.h"

extern SVECTOR g_MagicTrailAngles;
extern VECTOR g_MagicTrailScale;
extern ModelRenderDesc g_MagicTrail;
extern s16 g_MagicRingHeights[3];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern SVECTOR g_MagicLastPos;
extern SVECTOR g_MagicDirection;
extern u_long g_MagicTexture[];

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
void MagicDrawBattleImpact(void);

// A trail in the direction the caster's hand moves.
void MagicDrawTrail(void) {
    MATRIX world;
    MATRIX view;
    MATRIX direction;
    SVECTOR offset; // unused: left over, MagicDrawBeam in tail_beam.c gets `direction` from it
    MagicBottleEffect* effect = CURRENT_EFFECT;

    BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[7], &effect->pos);
    BattleMatrixFromDirection(&g_MagicDirection, &direction);
    RotMatrixYXZ(&g_MagicTrailAngles, &world);
    MulMatrix0(&direction, &world, &world);
    ScaleMatrix(&world, &g_MagicTrailScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicTrail, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == TRAIL_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    SVECTOR unused; // the original reserves this space
    SVECTOR pos;
    SVECTOR unused2; // the original reserves this space
    MagicBottleEffect* effect = CURRENT_EFFECT;
    MagicBottleEffect* child;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &pos);
    g_MagicDirection.vx = pos.vx - g_MagicLastPos.vx;
    g_MagicDirection.vy = pos.vy - g_MagicLastPos.vy;
    g_MagicDirection.vz = pos.vz - g_MagicLastPos.vz;
    g_MagicLastPos.vx = pos.vx;
    g_MagicLastPos.vy = pos.vy;
    g_MagicLastPos.vz = pos.vz;
    if (effect->frame == 28) {
        BattlePlaySoundAtActor(0x30, effect->target, 0);
    }
    if (effect->frame == 54) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTrail)];
        child->target = effect->target;
        BattlePlaySoundAtActor(0xD4, effect->target, 0);
    }
    if (effect->frame == 60) {
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &effect->pos);
        effect->pos.vy = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->type = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBattleImpact)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        for (i = 0; i < 8; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPetal)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->angles.vx = i / 4 * 0x100 + 0x200;
            child->angles.vy = i * 0x400;
            child->turn = 0x100;
            child->height = 1000;
            child->type = i / 4 * 2 - 1;
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShell)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        BattlePlaySoundAtActor(0x98, effect->target, 0);
    }
    if (effect->frame >= 60 && effect->frame < 66 && !(effect->frame % 2)) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->pos.vy += g_MagicRingHeights[(effect->frame - 60) / 2];
        child->type = 1;
    }
    if (effect->frame >= 60 && effect->frame < 80) {
        for (i = 0; i < 3; i++) {
            angle = rand() % 0x1000;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->angles.vx = (rsin(angle) * 300) >> 12;
            child->angles.vz = (rcos(angle) * 300) >> 12;
            child->angles.vy = -rand() % 100;
        }
    }
    if (effect->frame == 80) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        BattlePlaySoundAtActor(0xFA, effect->target, 0);
    }
    effect->frame++;
    if (effect->frame == UPDATE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)].target = caster;
    MagicInitShards();
}
