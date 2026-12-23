//! PSYQ=3.3 CC1=2.6.3
// blaster
#include "blaster.h"

extern s16 g_MagicHeadLevel;
extern VECTOR g_MagicHeadScale;
extern ModelRenderDesc g_MagicHead;
extern SpriteRenderDesc g_MagicHeadGlow;
extern SVECTOR g_MagicHeadRotation;
extern SVECTOR g_MagicHeadPos;
extern s32 g_MagicHeadModel1[];
extern s32 g_MagicHeadModel2[];
extern s32 g_MagicHeadModel3[];

// The tip of the beam. It reaches the target after six frames and leaves smoke on the way.
void MagicDrawBeamHead(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;
    MagicBlastEffect* smoke;
    MATRIX matrix;
    MATRIX view;
    s32 flag;
    s32 frame = effect->frame > 6 ? 6 : effect->frame;

    g_MagicHeadPos.vx = 0;
    g_MagicHeadPos.vy = 0;
    g_MagicHeadPos.vz = effect->scale * frame / 6;
    g_MagicBurstBasis.t[0] = effect->pos.vx;
    g_MagicBurstBasis.t[1] = effect->pos.vy;
    g_MagicBurstBasis.t[2] = effect->pos.vz;
    SetRotMatrix(&g_MagicBurstBasis);
    SetTransMatrix(&g_MagicBurstBasis);
    RotTransSV(&g_MagicHeadPos, &g_MagicHeadPos, &flag);
    RotMatrixYXZ(&g_MagicHeadRotation, &matrix);
    MulMatrix0(&g_MagicBurstBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicHeadScale);
    matrix.t[0] = g_MagicHeadPos.vx;
    matrix.t[1] = g_MagicHeadPos.vy;
    matrix.t[2] = g_MagicHeadPos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicHead.color = 0x1000 - g_MagicHeadLevel * 512;
    SetFarColor(0, 0, 0);
    g_MagicHead.model = g_MagicHeadModel1;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicHead.model = g_MagicHeadModel2;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicHead.model = g_MagicHeadModel3;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&g_MagicHeadPos, 0x3000, 0);
    g_MagicHeadGlow.color.r = g_MagicHeadGlow.color.g = g_MagicHeadGlow.color.b = g_MagicHeadLevel * 20;
    g_MagicHeadGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHeadGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 5) {
            smoke = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            smoke->pos.vx = g_MagicHeadPos.vx;
            smoke->pos.vy = g_MagicHeadPos.vy;
            smoke->pos.vz = g_MagicHeadPos.vz;
        }
        if (effect->frame >= 7) {
            g_MagicHeadLevel -= 2;
        }
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
