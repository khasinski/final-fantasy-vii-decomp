//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#ifdef RETAIL_JP
#define STAR_END 24
#else
#define STAR_END 25
#endif

#define RING_FRAMES 20 // to the target

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 scale;
    s16 pad16;
    s16 target;
    s16 pad1A[3];
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern s32 g_MagicStarFrames[2]; // a SpriteAnim, of which only the length is read
extern SpriteRenderDesc g_MagicStar;
extern ModelRenderDesc g_MagicRing;
extern SVECTOR g_MagicRingRotation;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

void MagicDrawStar(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicStar.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        if (++effect->frame == g_MagicStarFrames[1]) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Grows on its way.
void MagicDrawRing(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;
    MATRIX facing;
    VECTOR scale;

    BattleMatrixFromDirection(&effect->velocity, &facing);
    RotMatrixYXZ(&g_MagicRingRotation, &matrix);
    MulMatrix0(&facing, &matrix, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->scale += 400;
        if (++effect->frame == RING_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateWaves(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;
    MagicWaveEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 10) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / RING_FRAMES;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / RING_FRAMES;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / RING_FRAMES;
        child->scale = 0x800;
    }
    if (effect->frame >= 16 && effect->frame < STAR_END) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
        child->velocity.vx = (rcos((effect->frame << 9) - 0x2400) * 60) >> 12;
        child->velocity.vy = (rsin((effect->frame << 9) - 0x2400) * 60) >> 12;
        child->pos.vx = effect->velocity.vx + child->velocity.vx * 10;
        child->pos.vy = effect->velocity.vy + child->velocity.vy * 10;
        child->pos.vz = effect->velocity.vz;
    }
    if (++effect->frame == 24) {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnWaves(s32 target, s32 caster) {
    SVECTOR direction; // unused: left over, MagicAttachTarget in mgbeam.c turns its beam to the target by it
    MagicWaveEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWaves)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnWaves);
    BattlePlaySoundAtActor(0x118, caster, 0x40);
}
