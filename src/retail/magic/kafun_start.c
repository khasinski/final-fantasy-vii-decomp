//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicPollenEffect;

extern MagicPollenEffect g_BattleEffectSlots[];
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicPollen;

extern MagicPollen g_MagicPollen[200];
extern s16 g_MagicConeLevel;
extern VECTOR g_MagicConeScale;
extern ModelRenderDesc g_MagicCone;
extern s16 g_MagicMouthBone;
extern u_long g_MagicTexture[];

MagicPollen* MagicAddPollen(void);
void MagicDrawMist(void);
void MagicDrawPollen(MagicPollenEffect* effect);
void MagicDrawImpact(void);

// Eight new grains a frame; ends when the last one is gone.
void MagicUpdatePollen(void) {
    MagicPollenEffect* effect = CURRENT_EFFECT;
    MagicPollen* pollen;
    s16 count;
    s16 i;

    MagicDrawPollen(effect);
    if (g_BattlePaused) {
        return;
    }
    effect->speed += 8;
    if (effect->frame >= 1 && effect->frame < 25) {
        for (i = 0; i < 8; i++) {
            pollen = MagicAddPollen();
            if (pollen != NULL) {
                pollen->radius = rand() % 512;
                pollen->angle = rand() & 0xFFF;
            }
        }
    }
    i = 0;
    count = 0;
    for (; i < 200; i++) {
        if (g_MagicPollen[i].active) {
            g_MagicPollen[i].angle -= 128;
            count++;
            if (++g_MagicPollen[i].frame == 25) {
                g_MagicPollen[i].active = 0;
            }
        }
    }
    if (++effect->frame >= 26 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawCone(void) {
    MATRIX matrix;
    MATRIX view;
    MagicPollenEffect* effect = CURRENT_EFFECT;

    effect->velocity.vx = -effect->frame << 7;
    RotMatrixYXZ(&effect->velocity, &matrix);
    g_MagicConeScale.vy = effect->scale;
    g_MagicConeScale.vx = g_MagicConeScale.vz = (effect->speed + 256) * 26;
    ScaleMatrix(&matrix, &g_MagicConeScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicCone.color = g_MagicConeLevel << 4;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCone, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->speed += 8;
        if (effect->frame < 8) {
            g_MagicConeLevel++;
        }
        if (effect->frame >= 38) {
            g_MagicConeLevel--;
        }
        if (++effect->frame == 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    MagicPollenEffect* effect = CURRENT_EFFECT;
    MagicPollenEffect* child;
    SVECTOR distance;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePollen)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 20;
        child->velocity.vy = 0;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 20;
        child->speed = 0;
        child->angle = angle;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCone)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vz = 1024;
        child->velocity.vy = angle - 1024;
        distance.vx = effect->velocity.vx - effect->pos.vx;
        distance.vz = effect->velocity.vz - effect->pos.vz;
        child->scale = (s16)SquareRoot0(distance.vx * distance.vx + distance.vz * distance.vz) * 0x1500 / 2800;
        child->speed = 0;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMist)];
        child->pos.vx = 0;
        child->pos.vy = -100;
        child->pos.vz = 2000;
        child->scale = 0xF00;
        child->angle = 6;
        child->kind = 0;
    }
    if (effect->frame == 40) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 33 && effect->frame < 44) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            child->pos.vx = effect->velocity.vx + rand() % 1400 - 700;
            child->pos.vy = effect->velocity.vy + rand() % 1400 - 700;
            child->pos.vz = effect->velocity.vz + rand() % 1400 - 700;
        }
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicPollenEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    s16 i;

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[g_MagicMouthBone], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    for (i = 0; i < 200; i++) {
        g_MagicPollen[i].active = 0;
    }
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x69, caster, 0x40);
}

void MagicStartAlternate(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x69, caster, 0x40);
    g_MagicMouthBone = 9;
}
