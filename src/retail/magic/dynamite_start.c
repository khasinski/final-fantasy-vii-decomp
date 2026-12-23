//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 heading;
    s16 pad16[2];
    s16 picture;
    s16 pad1C;
    s16 caster;
} MagicBombEffect;

extern MagicBombEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicBlast;
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicRandomOffset(s16 length, s16 spread, SVECTOR* offset);
void MagicDrawStick(void);
void MagicDrawHeldStick(void);
void MagicDrawDebris(void);

void MagicDrawBlast(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    SVECTOR unused[3];
    VECTOR scale;
    MagicBombEffect* effect = CURRENT_EFFECT;

    rotation.vy = effect->frame * 32;
    rotation.vx = rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->frame * 200 + 0x400;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBlast.color = effect->frame * 120;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateBomb(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 17) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHeldStick)];
        child->caster = effect->caster;
    }
    if (effect->frame == 42) {
        BattlePlaySoundAtActor(0x116, effect->caster, 0x40);
    }
    if (effect->frame == 70) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStick)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[9], &child->pos);
        child->heading = ratan2(effect->velocity.vx - child->pos.vx, effect->velocity.vz - child->pos.vz);
        child->velocity.vx = (effect->velocity.vx - child->pos.vx) / 20;
        child->velocity.vy = -200;
        child->velocity.vz = (effect->velocity.vz - child->pos.vz) / 20;
    }
    if (effect->frame == 110) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == 90) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->velocity.vz;
        for (i = 0; i < 20; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vz = effect->velocity.vz;
            child->pos.vy = 0;
            MagicRandomOffset(-300, 50, &child->velocity);
            child->picture = rand() % 3;
        }
        BattlePlaySoundAtActor(0xFA, -1, 0x40);
    }
    if (++effect->frame == 120) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicBombEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBomb)];
    BattleEntityGetCenter(targets, &effect->velocity);
    effect->caster = caster;
}
