//! PSYQ=3.3 CC1=2.6.3
#include "jibaku2.h"

#define DEBRIS_COUNT 12
#define RAY_COUNT 12
#define DEBRIS_KINDS 20
#define EXPLODE_FRAME 15
#define SHOCKWAVES_END 27
#define BURN_START 33
#define BURN_END 44
#define HIT_FRAME 40
#define ATTACK_FRAMES 50

extern u_long g_MagicTexture[];

void MagicRandomOffset(s32 base, s32 range, SVECTOR* out);
void MagicDrawDebris(void);
void MagicDrawShockwave(void);

// The caster crumbles in small bursts, blows up and burns out.
void MagicUpdateAttack(void) {
    SVECTOR offset;
    SVECTOR rotation;
    MATRIX matrix;
    long flag;
    MagicBlastEffect* effect = CURRENT_EFFECT;
    MagicBlastEffect* child;
    s16 angle;
    s16 i;
    s32 step;

    if (!g_BattlePaused) {
        if (effect->frame < EXPLODE_FRAME) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
            child->pos.vy = effect->velocity.vy + rand() % 1200 - 600;
            child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
            child->kind = rand() % BURST_SMALL_KINDS;
        }
        if (effect->frame == EXPLODE_FRAME) {
            for (i = 0; i < DEBRIS_COUNT; i++) {
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawDebris)];
                child->pos.vx = effect->velocity.vx + rand() % 400 - 200;
                child->pos.vz = effect->velocity.vz + rand() % 400 - 200;
                child->pos.vy = 0;
                MagicRandomOffset(-300, 100, &child->velocity);
                child->kind = rand() % DEBRIS_KINDS;
            }
            for (i = 0; i < RAY_COUNT; i++) {
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawRay)];
                child->pos.vx = effect->velocity.vx;
                child->pos.vy = 0;
                child->pos.vz = effect->velocity.vz;
                angle = -rand() % 1024;
                child->elevation = angle;
                offset.vx = (rcos(angle) * 200) >> 12;
                offset.vy = (rsin(angle) * 200) >> 12;
                offset.vz = 0;
                rotation.vx = rotation.vz = 0;
                child->kind = rotation.vy = (i * 0x1000) >> 4;
                RotMatrixYXZ(&rotation, &matrix);
                matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
                SetRotMatrix(&matrix);
                SetTransMatrix(&matrix);
                RotTransSV(&offset, &child->velocity, &flag);
            }
            BattlePlaySoundAtActor(0x98, effect->caster, 0);
        }
        if (effect->frame >= EXPLODE_FRAME && effect->frame < SHOCKWAVES_END && effect->frame % 4 == 0) {
            step = (effect->frame - EXPLODE_FRAME) >> 2; // a turn has three
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShockwave)];
            child->pos.vx = effect->velocity.vx + ((rsin(step * 0x555) * 1200) >> 12);
            child->pos.vy = 0;
            child->pos.vz = effect->velocity.vz + ((rcos(step * 0x555) * 1200) >> 12);
        }
        if (effect->frame > EXPLODE_FRAME && effect->frame < EXPLODE_FRAME + 6) {
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
                child->pos.vx = effect->velocity.vx + rand() % 1600 - 800;
                child->pos.vy = -rand() % 1200;
                child->pos.vz = effect->velocity.vz + rand() % 1600 - 800;
            }
            for (i = 0; i < 8; i++) {
                angle = rand() % 0x1000;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
                child->pos.vx = effect->velocity.vx;
                child->pos.vy = -200;
                child->pos.vz = effect->velocity.vz;
                child->velocity.vx = (rsin(angle) * 60) >> 12;
                child->velocity.vz = (rcos(angle) * 60) >> 12;
                child->velocity.vy = -rand() % 40 - 120;
                child->kind = BURST_FLYING;
            }
        }
        if (effect->frame >= BURN_START && effect->frame < BURN_END) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
            child->pos.vy = effect->velocity.vy + rand() % 1200 - 600;
            child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
            child->kind = 4;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
            child->pos.vy = effect->velocity.vy + rand() % 1200 - 600;
            child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
            child->kind = 6;
        }
        if (effect->frame == HIT_FRAME) {
            BattleQueueTargetImpact(effect->target);
        }
        if (++effect->frame == ATTACK_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicBlastEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x13E, caster, 0);
    BattleEffectRegister(MagicUpdateDarkness);
}
