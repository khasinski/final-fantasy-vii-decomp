//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14;
    s16 picture;
    s16 length;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicBoltEffect;

extern MagicBoltEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicSpark;
extern VECTOR g_MagicSparkScale;
extern u_long* g_MagicSparkModels[4];
extern MATRIX g_MagicBeamBasis;
extern CVECTOR g_BattleStageFarColor;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MagicDrawFlash(void);
void MagicDrawBall(void);
void MagicDrawBolt(void);
void MagicDrawBeamHead(void);
void MagicDrawImpact(void);

void MagicDrawSpark(void) {
    MATRIX matrix;
    MATRIX view;
    MagicBoltEffect* effect = CURRENT_EFFECT;

    RotMatrix(&effect->velocity, &matrix);
    MulMatrix0(&g_MagicBeamBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicSparkScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicSpark.color = 128 - effect->frame * 32;
    g_MagicSpark.model = g_MagicSparkModels[effect->picture];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 4) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    MagicBoltEffect* effect = CURRENT_EFFECT;
    MagicBoltEffect* child;
    SVECTOR distance;
    SVECTOR unused[2];
    s16 length;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame < 12 && effect->frame % 4 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame >= 20 && effect->frame < 28) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->picture = rand() % 4;
        child->velocity.vx = -0x400;
        child->velocity.vz = 0;
        child->velocity.vy = rand() % 4096;
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBolt)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        distance.vx = effect->velocity.vx - child->pos.vx;
        distance.vy = effect->velocity.vy - child->pos.vy;
        distance.vz = effect->velocity.vz - child->pos.vz;
        length = SquareRoot0(distance.vx * distance.vx + distance.vy * distance.vy + distance.vz * distance.vz);
        child->length = length * 0x1200 / 3000;
        child->pad1A = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamHead)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->length = length;
        child->pad1A = 0;
    }
    if (effect->frame >= 28 && effect->frame < 43) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
            child->pos.vy = effect->velocity.vy + rand() % 1200 - 600;
            child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
        }
    }
    if (effect->frame == 35) {
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0xFA, effect->target, 0x40);
    }
    if (++effect->frame == 45) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    SVECTOR direction;

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    direction.vx = effect->velocity.vx - effect->pos.vx;
    direction.vy = effect->velocity.vy - effect->pos.vy;
    direction.vz = effect->velocity.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBeamBasis);
    effect->target = target;
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 20);
    BattlePlaySoundAtActor(0x1C8, caster, 0x40);
}
