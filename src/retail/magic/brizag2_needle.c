//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    VECTOR direction;
    s16 scale;
    s16 speed;
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
#define NEEDLE_MATRIX ((MATRIX*)0x1F800054)
#define NEEDLE_SCALE ((VECTOR*)0x1F800074)
#define NEEDLE_DIRECTION ((VECTOR*)0x1F800084)
#define NEEDLE_AXIS ((VECTOR*)0x1F800094)

extern VECTOR g_MagicNeedleWay; // of the sprite
extern SpriteRenderDesc g_MagicNeedle;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// Flies on in its direction.
void MagicDrawNeedle(void) {
    MagicIceEffect* effect = CURRENT_EFFECT;
    s32 speed;

    *NEEDLE_DIRECTION = effect->direction;
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicNeedleWay, NEEDLE_DIRECTION, NEEDLE_AXIS), NEEDLE_MATRIX,
                         NEEDLE_AXIS);
    NEEDLE_MATRIX->t[0] = effect->pos.vx;
    NEEDLE_MATRIX->t[1] = effect->pos.vy;
    NEEDLE_MATRIX->t[2] = effect->pos.vz;
    NEEDLE_SCALE->vx = NEEDLE_SCALE->vy = NEEDLE_SCALE->vz = effect->scale;
    ScaleMatrix(NEEDLE_MATRIX, NEEDLE_SCALE);
    CompMatrix(&g_BattleWorldView.m, NEEDLE_MATRIX, NEEDLE_MATRIX);
    SetRotMatrix(NEEDLE_MATRIX);
    SetTransMatrix(NEEDLE_MATRIX);
    g_MagicNeedle.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicNeedle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        speed = effect->speed;
        effect->pos.vx += (speed * NEEDLE_DIRECTION->vx) >> 12;
        effect->pos.vy += (speed * NEEDLE_DIRECTION->vy) >> 12;
        effect->pos.vz += (speed * NEEDLE_DIRECTION->vz) >> 12;
        effect->frame++;
    }
}
