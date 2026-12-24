//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define HAMMER_FRAMES 26
#define GROW_FRAMES 8
#define SWING_START 10
#define SWING_END 14
#define IMPACT_FRAME 16
#define DUST_END 18 // no new dust after that
#define MAX_HAMMER_RADIUS 1900
#define MAX_DUST_RADIUS 1266
#define DUST_FRAMES 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 yaw;
    s16 scale;
    s16 growth;
    s16 distance;
    s16 height;
    s16 target;
    s16 pad1C[2];
} MagicHammerEffect;

// The ring of dust, or one cloud of it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius; // of the ring
    s16 spread; // of the ring: how far from the radius a cloud can start
    s16 pad10;
    s16 scale;
    s16 speed; // of the clouds in the ring
    s16 velocityX; // of a cloud
    s16 velocityZ;
    s16 pad1A[3];
} MagicDustEffect;

extern MagicHammerEffect g_BattleEffectSlots[];
extern s32 g_MagicHammer[];
extern BattleSpriteDesc g_MagicDust;
extern MagicHammerEffect* g_MagicPageTask;

void MagicSelectPage(void);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// Grows beside the target, then swings down on it.
void MagicDrawHammer(void) {
    MagicHammerEffect* effect = CURRENT_EFFECT;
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
        if (effect->frame == IMPACT_FRAME) {
            BattleQueueTargetImpact(effect->target);
        }
        if (effect->frame >= SWING_START && effect->frame < SWING_END) {
            effect->angle += effect->spin;
        }
        if (effect->frame < GROW_FRAMES) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

// A cloud of dust that runs away from the target along the ground.
void MagicDrawDust(void) {
    MagicDustEffect* effect = (MagicDustEffect*)CURRENT_EFFECT;

    g_MagicDust.u = effect->frame * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= DUST_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocityX;
        effect->pos.vz += effect->velocityZ;
        effect->frame++;
    }
}

// Nine clouds a frame in a ring around the target while the hammer comes down.
void MagicUpdateDust(void) {
    MagicDustEffect* effect = (MagicDustEffect*)CURRENT_EFFECT;
    MagicDustEffect* dust;
    VECTOR direction;
    s32 distance;
    s32 speed;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= SWING_END && effect->frame < DUST_END) {
        for (i = 0; i < 9; i++) {
            dust = (MagicDustEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            direction.vx = rand() % 1200 - 600;
            direction.vy = 0;
            direction.vz = rand() % 1200 - 600;
            VectorNormal(&direction, &direction);
            distance = effect->radius - effect->spread + rand() % (effect->spread * 2);
            dust->pos.vx = effect->pos.vx + ((distance * direction.vx) >> 12);
            dust->pos.vy = effect->pos.vy;
            dust->pos.vz = effect->pos.vz + ((distance * direction.vz) >> 12);
            dust->scale = effect->scale;
            speed = effect->speed + rand() % 32;
            dust->velocityX = (speed * direction.vx) >> 12;
            dust->velocityZ = (speed * direction.vz) >> 12;
        }
    }
    if (effect->frame >= HAMMER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnHammer(s32 target, s32 caster) {
    MagicHammerEffect* effect;
    MagicDustEffect* dust;
    s32 radius;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHammer)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[10], &effect->pos);
    radius = g_BattleModels[target].collisionRadius + 288;
    if (radius > MAX_HAMMER_RADIUS) {
        radius = MAX_HAMMER_RADIUS;
    }
    effect->angle = 0;
    effect->spin = -0x100;
    effect->yaw = g_BattleModels[target].rootRot.vy;
    effect->scale = 0;
    effect->growth = (radius << 12) / 6000;
    effect->target = target;
    effect->distance = radius * 750 / 650;
    effect->height = radius * 750 / 900;
    dust = (MagicDustEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDust)];
    if (radius > MAX_DUST_RADIUS) {
        radius = MAX_DUST_RADIUS;
    }
    dust->pos = effect->pos;
    dust->radius = radius / 2;
    dust->spread = dust->radius / 2;
    dust->scale = (radius << 12) / 350;
    dust->speed = radius / 12;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xA4);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    MagicAnimationRegister(targets, caster, 5, MagicSpawnHammer);
}
