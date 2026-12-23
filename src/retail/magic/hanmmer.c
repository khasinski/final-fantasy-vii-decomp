//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SCRATCH_MODEL ((ModelRenderDesc*)0x1F800000)
#define HAMMER_FRAMES 26
#define DUST_FRAMES 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle; // of the dust: how far from the target it rises
    s16 spin;  // of the dust: half the spread of that
    s16 yaw;
    s16 scale;
    s16 growth; // of the dust: speed
    s16 distance; // of a cloud of dust: its velocity along x
    s16 height;   // of a cloud of dust: its velocity along z
    s16 target;
    s16 pad1C[2];
} MagicHammerEffect;

extern MagicHammerEffect g_BattleEffectSlots[];
extern s32 g_MagicHammer[];
extern BattleSpriteDesc g_MagicDust;
extern MagicHammerEffect* g_MagicPageTask;

void MagicSelectPage(void);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// Grows beside the target, then swings down on it.
void MagicDrawHammer(void) {
    MagicHammerEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* model = SCRATCH_MODEL;
    SVECTOR swing;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX facing;
    VECTOR scale;

    swing.vx = 0;
    swing.vy = 0;
    swing.vz = effect->angle;
    RotMatrix(&swing, &matrix);
    offset.vx = effect->distance;
    offset.vy = 0;
    offset.vz = 0;
    rotation.vx = 0;
    rotation.vy = effect->yaw + 0x400;
    rotation.vz = 0;
    RotMatrix(&rotation, &facing);
    MulMatrix0(&facing, &matrix, &matrix);
    ApplyMatrix(&facing, &offset, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy - effect->height;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicHammer;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= HAMMER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 16) {
            BattleQueueTargetImpact(effect->target);
        }
        if (effect->frame >= 10 && effect->frame < 14) {
            effect->angle += effect->spin;
        }
        if (effect->frame < 8) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

// A cloud of dust that runs away from the target along the ground.
void MagicDrawDust(void) {
    MagicHammerEffect* effect = CURRENT_EFFECT;

    g_MagicDust.u = effect->frame * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= DUST_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->distance;
        effect->pos.vz += effect->height;
        effect->frame++;
    }
}

// Nine clouds a frame in a ring around the target while the hammer comes down.
void MagicUpdateDust(void) {
    MagicHammerEffect* effect = CURRENT_EFFECT;
    MagicHammerEffect* dust;
    VECTOR direction;
    s32 distance;
    s32 speed;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 14 && effect->frame < 18) {
        for (i = 0; i < 9; i++) {
            dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            direction.vx = rand() % 1200 - 600;
            direction.vy = 0;
            direction.vz = rand() % 1200 - 600;
            VectorNormal(&direction, &direction);
            distance = effect->angle - effect->spin + rand() % (effect->spin * 2);
            dust->pos.vx = effect->pos.vx + ((distance * direction.vx) >> 12);
            dust->pos.vy = effect->pos.vy;
            dust->pos.vz = effect->pos.vz + ((distance * direction.vz) >> 12);
            dust->scale = effect->scale;
            speed = effect->growth + rand() % 32;
            dust->distance = (speed * direction.vx) >> 12;
            dust->height = (speed * direction.vz) >> 12;
        }
    }
    if (effect->frame >= HAMMER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnHammer(s32 target, s32 caster) {
    MagicHammerEffect* effect;
    MagicHammerEffect* dust;
    s32 radius;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHammer)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[10], &effect->pos);
    radius = g_BattleModels[target].collisionRadius + 288;
    if (radius > 1900) {
        radius = 1900;
    }
    effect->angle = 0;
    effect->spin = -0x100;
    effect->yaw = g_BattleModels[target].rootRot.vy;
    effect->scale = 0;
    effect->growth = (radius << 12) / 6000;
    effect->target = target;
    effect->distance = radius * 750 / 650;
    effect->height = radius * 750 / 900;
    dust = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDust)];
    if (radius > 1266) {
        radius = 1266;
    }
    dust->pos = effect->pos;
    dust->angle = radius / 2;
    dust->spin = dust->angle / 2;
    dust->scale = (radius << 12) / 350;
    dust->growth = radius / 12;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xA4);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    MagicAnimationRegister(targets, caster, 5, MagicSpawnHammer);
}
