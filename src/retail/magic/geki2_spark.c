//! PSYQ=3.3 CC1=2.6.3
#include "geki2.h"

extern SpriteRenderDesc g_MagicSpark;
extern SVECTOR g_MagicSparkOffset;
extern SVECTOR g_MagicSparkPos;

// A puff of dust that swings about its centre, less and less. Its slot holds the rotation as the velocity,
// the turn per frame as the angle and the distance from the centre as the speed.
void MagicDrawSpark(void) {
    MATRIX matrix;
    s32 flag;
    MagicQuakeEffect* effect = CURRENT_EFFECT;

    g_MagicSparkOffset.vy = effect->speed;
    RotMatrixYXZ(&effect->velocity, &matrix);
    SetRotMatrix(&matrix);
    // A mistake of the original: the position is set only after it has been loaded.
    SetTransMatrix(&matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    RotTransSV(&g_MagicSparkOffset, &g_MagicSparkPos, &flag);
    BattleSetBillboardMatrix(&g_MagicSparkPos, 0x1200, 0);
    g_MagicSpark.frameIndex = effect->frame >> 1;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->velocity.vx += effect->angle;
        effect->angle -= effect->angle / 4;
        if (++effect->frame == g_MagicDustFrameCount * 2) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
