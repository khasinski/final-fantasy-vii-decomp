//! PSYQ=3.3 CC1=2.6.3
#include "reito.h"

extern SpriteRenderDesc g_MagicMuzzle;
extern s32 g_MagicMuzzleFrames;
extern SVECTOR g_MagicMuzzleAngles;
extern VECTOR g_MagicMuzzleScale;
extern SpriteRenderDesc g_MagicSpark;
extern s32 g_MagicSparkFrames;

void MagicDrawMuzzle(void) {
    MATRIX matrix;
    MagicFreezeEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicMuzzleAngles, &matrix);
    MulMatrix0(&g_MagicHeading, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicMuzzleScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicMuzzle.frameIndex = effect->frame % g_MagicMuzzleFrames;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMuzzle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A spark that circles its place and rises.
void MagicDrawOrbitSpark(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    SVECTOR pos;

    pos.vx = effect->pos.vx + (rcos(effect->angle) * effect->radius >> 12);
    pos.vz = effect->pos.vz + (rsin(effect->angle) * effect->radius >> 12);
    pos.vy = effect->pos.vy;
    BattleSetBillboardMatrix(&pos, 0x2000, 0);
    g_MagicSpark.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 50;
        effect->angle += 0x100;
        effect->frame++;
        if (effect->frame == g_MagicSparkFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
