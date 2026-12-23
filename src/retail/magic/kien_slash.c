//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[6];
} MagicSlashEffect;

extern MagicSlashEffect g_BattleEffectSlots[];
extern s32 g_MagicSlashFrameCount; // of its animation
extern SpriteRenderDesc g_MagicSlash;
extern MATRIX g_MagicSlashMatrix;
extern MATRIX g_MagicSlashTurn;

MATRIX* MagicSetTurnedMatrix(SVECTOR* pos, SVECTOR rotation, s16 scale) {
    VECTOR unused;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)g_MagicSlashMatrix.t, &flag);
    g_MagicSlashMatrix.m[0][0] = g_MagicSlashMatrix.m[1][1] = g_MagicSlashMatrix.m[2][2] = scale;
    MulMatrix(&g_MagicSlashMatrix, &g_BattleWorldView.m);
    RotMatrixYXZ(&rotation, &g_MagicSlashTurn);
    MulMatrix(&g_MagicSlashMatrix, &g_MagicSlashTurn);
    SetRotMatrix(&g_MagicSlashMatrix);
    SetTransMatrix(&g_MagicSlashMatrix);
    return &g_MagicSlashMatrix;
}

void MagicDrawSlash(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    MagicSetTurnedMatrix(&effect->pos, effect->rotation, 0x1600);
    g_MagicSlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= g_MagicSlashFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
