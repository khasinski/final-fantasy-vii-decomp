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
extern u16 g_MagicHeadLevel;
extern MATRIX g_MagicPathMatrix;
extern SVECTOR g_MagicHeadPos;
extern SVECTOR g_MagicHeadRotation;
extern VECTOR g_MagicHeadScale;
extern ModelRenderDesc g_MagicHead;
extern SpriteRenderDesc g_MagicHeadGlow;
extern u_long g_MagicHeadModel0[];
extern u_long g_MagicHeadModel1[];
extern u_long g_MagicHeadModel2[];

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// The tip of the bolt: three shells and a flickering glow.
void MagicDrawHead(void) {
    MATRIX matrix;
    MATRIX view;
    s32 flag;
    MagicBoltEffect* effect = CURRENT_EFFECT;

    g_MagicHeadPos.vx = 0;
    g_MagicHeadPos.vy = 0;
    g_MagicHeadPos.vz = effect->length * effect->frame / 10;
    g_MagicPathMatrix.t[0] = effect->pos.vx;
    g_MagicPathMatrix.t[1] = effect->pos.vy;
    g_MagicPathMatrix.t[2] = effect->pos.vz;
    SetRotMatrix(&g_MagicPathMatrix);
    SetTransMatrix(&g_MagicPathMatrix);
    RotTransSV(&g_MagicHeadPos, &g_MagicHeadPos, &flag);
    RotMatrixYXZ(&g_MagicHeadRotation, &matrix);
    MulMatrix0(&g_MagicPathMatrix, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicHeadScale);
    matrix.t[0] = g_MagicHeadPos.vx;
    matrix.t[1] = g_MagicHeadPos.vy;
    matrix.t[2] = g_MagicHeadPos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicHead.color = g_MagicHeadLevel * 16;
    g_MagicHead.model = g_MagicHeadModel0;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicHead.model = g_MagicHeadModel1;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicHead.model = g_MagicHeadModel2;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&g_MagicHeadPos, 0x3000, 0);
    g_MagicHeadGlow.color.r = g_MagicHeadGlow.color.g = g_MagicHeadGlow.color.b = (s16)g_MagicHeadLevel * 20;
    g_MagicHeadGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHeadGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 9) {
            g_MagicHeadLevel--;
        }
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
