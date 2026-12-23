//! PSYQ=3.3 CC1=2.6.3
#include "mgbeam.h"

#define BEAM_FRAMES 15 // then the target is hit
#define PATH_FRAMES 40
#define RINGS_PER_FRAME 3

extern VECTOR g_MagicRingScale;
extern ModelRenderDesc g_MagicRing;
extern SVECTOR g_MagicRingAngles;
extern u8 g_BattleHitActor;
extern u_long g_MagicRingTexture[];
extern u_long g_MagicTexture[];

void MagicDrawRing(void) {
    MATRIX matrix;
    MATRIX unused; // the original reserves this space
    MagicBeamEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicRingAngles, &matrix);
    MulMatrix0(&g_MagicHeading, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicRingScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 7) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Three rings leave the muzzle every frame and turn about each other. Puffs rise where they hit.
void MagicUpdatePath(void) {
    SVECTOR unused; // the original reserves this space
    SVECTOR offset;
    SVECTOR velocity;
    SVECTOR muzzle;
    VECTOR unused2[2]; // the original reserves this space
    s32 flag;
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MagicBeamEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        muzzle.vx = 0;
        muzzle.vy = 0;
        muzzle.vz = 500;
        g_MagicHeading.t[0] = effect->pos.vx;
        g_MagicHeading.t[1] = effect->pos.vy;
        g_MagicHeading.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicHeading);
        SetTransMatrix(&g_MagicHeading);
        RotTransSV(&muzzle, &effect->pos, &flag);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMuzzle)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame < BEAM_FRAMES) {
        g_MagicHeading.t[0] = effect->pos.vx;
        g_MagicHeading.t[1] = effect->pos.vy;
        g_MagicHeading.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicHeading);
        SetTransMatrix(&g_MagicHeading);
        velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
        velocity.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_FRAMES;
        velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
        for (i = 0; i < RINGS_PER_FRAME; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            offset.vx = rcos((effect->frame << 9) + i * (0x1000 / RINGS_PER_FRAME)) >> 5;
            offset.vy = rsin((effect->frame << 9) + i * (0x1000 / RINGS_PER_FRAME)) >> 5;
            offset.vz = rand() % 100 - 50;
            RotTransSV(&offset, &child->pos, &flag);
            child->velocity.vx = velocity.vx;
            child->velocity.vy = velocity.vy;
            child->velocity.vz = velocity.vz;
        }
    }
    if (effect->frame >= 9 && effect->frame < 28) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
        BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 800 - 400;
        child->pos.vy += rand() % 800 - 400;
        child->pos.vz += rand() % 800 - 400;
        child->size = 0x3000;
        child->depth = -g_BattleModels[g_BattleHitActor].collisionRadius;
    }
    if (effect->frame == BEAM_FRAMES) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == PATH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR direction;
    MagicBeamEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[6], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    direction.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
    direction.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_FRAMES;
    direction.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
    BattleMatrixFromDirection(&direction, &g_MagicHeading);
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicRingTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x65, caster, 0);
}
