//! PSYQ=3.3 CC1=2.6.3
#include "altema.h"

#define STAR_FRAMES 15
#define RING_FRAMES 40
#define RING_FADE_FRAME 28

extern s32 g_MagicRingModel[];
extern s32 g_MagicGlowModel[];
extern BattleSpriteDesc g_MagicStarSprite;
extern MATRIX g_MagicStarMatrix;

// A star that flies out of the horizon. Its four pictures get larger or smaller.
void MagicDrawStar(void) {
    MagicAltemaEffect* effect = CURRENT_EFFECT;

    if (effect->u.star.fading) {
        g_MagicStarSprite.u = ((STAR_FRAMES - effect->frame) >> 2) << 5;
    } else {
        g_MagicStarSprite.u = (effect->frame >> 2) << 5;
    }
    g_MagicStarMatrix.m[0][0] = g_MagicStarMatrix.m[1][1] = effect->u.star.velocity.pad;
    g_MagicStarMatrix.t[0] = effect->u.star.pos.vx;
    g_MagicStarMatrix.t[1] = effect->u.star.pos.vy;
    g_MagicStarMatrix.t[2] = effect->u.star.pos.vz;
    SetRotMatrix(&g_MagicStarMatrix);
    SetTransMatrix(&g_MagicStarMatrix);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicStarSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= STAR_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->u.star.pos.vx += effect->u.star.velocity.vx;
        effect->u.star.pos.vy += effect->u.star.velocity.vy;
        effect->u.star.pos.vz += effect->u.star.velocity.vz;
    }
}

// Rings pass from left to right; the last one starts the next.
void MagicDrawRing(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicAltemaEffect* effect = CURRENT_EFFECT;
    MagicAltemaEffect* next;
    s32 level;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0x400;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->u.ring.x;
    matrix.t[1] = HORIZON_Y;
    matrix.t[2] = effect->u.ring.depth;
    scale.vx = scale.vy = scale.vz = effect->u.ring.size;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicRingModel;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = level = 0x80;
    SCRATCH_MODEL->tpage = BLEND_ADD;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= RING_FADE_FRAME) {
        SCRATCH_MODEL->color = level - (effect->frame - RING_FADE_FRAME) * 10;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->u.ring.x >= effect->u.ring.spacing) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->u.ring.last && effect->startFrame != EFFECT_DONE && effect->u.ring.x >= 0) {
        next = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        next->frame = effect->frame;
        next->u.ring.size = effect->u.ring.size;
        next->u.ring.depth = effect->u.ring.depth;
        next->u.ring.x = effect->u.ring.x - effect->u.ring.spacing;
        next->u.ring.speed = effect->u.ring.speed;
        next->u.ring.spacing = effect->u.ring.spacing;
        next->u.ring.last = 1;
        effect->u.ring.last = 0;
    }
    if (!g_BattlePaused) {
        effect->u.ring.x += effect->u.ring.speed;
        effect->frame++;
    }
}

// The light on the horizon while the flash builds up.
void MagicDrawGlow(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicAltemaEffect* effect = CURRENT_EFFECT;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = 0;
    matrix.t[1] = HORIZON_Y;
    matrix.t[2] = 0x200;
    scale.vx = scale.vy = scale.vz = effect->u.glow.size;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicGlowModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLASH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 20) {
            effect->u.glow.size += effect->u.glow.growth;
        }
        effect->frame++;
    }
}
