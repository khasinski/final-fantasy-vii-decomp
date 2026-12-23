//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 picture;
    s16 length;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicBoltEffect;

extern MagicBoltEffect g_BattleEffectSlots[];
extern s16 g_MagicBeamHeadLevel;
extern VECTOR g_MagicBeamHeadScale;
extern ModelRenderDesc g_MagicBeamHead;
extern SpriteRenderDesc g_MagicBeamGlow;
extern SVECTOR g_MagicBeamHeadRotation;
extern SVECTOR g_MagicBeamHeadPos;
extern MATRIX g_MagicBeamMatrix;
extern s32 g_MagicBeamHeadModel1[];
extern s32 g_MagicBeamHeadModel2[];
extern s32 g_MagicBeamHeadModel3[];

// The tip of the beam moves to the target within 6 frames.
void MagicDrawBeamHead(void) {
    MATRIX matrix;
    MATRIX view;
    s32 flag;
    MagicBoltEffect* effect = CURRENT_EFFECT;

    g_MagicBeamHeadPos.vx = 0;
    g_MagicBeamHeadPos.vy = 0;
    g_MagicBeamHeadPos.vz = effect->length * effect->frame / 6;
    g_MagicBeamMatrix.t[0] = effect->pos.vx;
    g_MagicBeamMatrix.t[1] = effect->pos.vy;
    g_MagicBeamMatrix.t[2] = effect->pos.vz;
    SetRotMatrix(&g_MagicBeamMatrix);
    SetTransMatrix(&g_MagicBeamMatrix);
    RotTransSV(&g_MagicBeamHeadPos, &g_MagicBeamHeadPos, &flag);
    RotMatrixYXZ(&g_MagicBeamHeadRotation, &matrix);
    MulMatrix0(&g_MagicBeamMatrix, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicBeamHeadScale);
    matrix.t[0] = g_MagicBeamHeadPos.vx;
    matrix.t[1] = g_MagicBeamHeadPos.vy;
    matrix.t[2] = g_MagicBeamHeadPos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBeamHead.color = g_MagicBeamHeadLevel << 4;
    g_MagicBeamHead.model = g_MagicBeamHeadModel1;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBeamHead.model = g_MagicBeamHeadModel2;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBeamHead.model = g_MagicBeamHeadModel3;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&g_MagicBeamHeadPos, 0x3000, 0);
    g_MagicBeamGlow.color.r = g_MagicBeamGlow.color.g = g_MagicBeamGlow.color.b = g_MagicBeamHeadLevel * 20;
    g_MagicBeamGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBeamGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 3) {
            g_MagicBeamHeadLevel--;
        }
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
