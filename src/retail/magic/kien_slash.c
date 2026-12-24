//! PSYQ=3.3 CC1=2.6.3
#include "kien.h"

#define BURST_SCALE 0x1600

extern s32 g_MagicBurstFrameCount; // of its animation
extern SpriteRenderDesc g_MagicBurst;
extern MATRIX g_MagicBurstMatrix;
extern MATRIX g_MagicBurstTurn;

// Like a billboard, but turned in the world.
MATRIX* MagicSetTurnedMatrix(SVECTOR* pos, SVECTOR rotation, s16 scale) {
    VECTOR direction; // unused: left over, MagicSetTurnedMatrix in hari1000.c normalizes the place into it
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)g_MagicBurstMatrix.t, &flag);
    g_MagicBurstMatrix.m[0][0] = g_MagicBurstMatrix.m[1][1] = g_MagicBurstMatrix.m[2][2] = scale;
    MulMatrix(&g_MagicBurstMatrix, &g_BattleWorldView.m);
    RotMatrixYXZ(&rotation, &g_MagicBurstTurn);
    MulMatrix(&g_MagicBurstMatrix, &g_MagicBurstTurn);
    SetRotMatrix(&g_MagicBurstMatrix);
    SetTransMatrix(&g_MagicBurstMatrix);
    return &g_MagicBurstMatrix;
}

void MagicDrawBurst(void) {
    MagicBladeEffect* effect = CURRENT_EFFECT;

    MagicSetTurnedMatrix(&effect->pos, effect->velocity, BURST_SCALE);
    g_MagicBurst.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= g_MagicBurstFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
