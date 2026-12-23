//! PSYQ=3.3 CC1=2.6.3
#include "energy.h"

extern s16 g_MagicHeadLevel;
extern VECTOR g_MagicHeadScale;
extern ModelRenderDesc g_MagicHead;
extern s32 g_MagicHeadCoreModel[];
extern s32 g_MagicHeadGlowModel[];
extern s32 g_MagicHeadHaloModel[];
extern SpriteRenderDesc g_MagicHeadFlare;
extern SVECTOR g_MagicHeadRotation;
extern SVECTOR g_MagicHeadPos;

// The head of the beam flies ahead of it and fades out when it has arrived.
void MagicDrawBeamHead(void) {
    MagicEnergyEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX world;
    MATRIX view;
    long flag;

    g_MagicHeadPos.vx = 0;
    g_MagicHeadPos.vy = 0;
    g_MagicHeadPos.vz = effect->length * effect->frame / 6;
    g_MagicBeamBasis.t[0] = effect->pos.vx;
    g_MagicBeamBasis.t[1] = effect->pos.vy;
    g_MagicBeamBasis.t[2] = effect->pos.vz;
    SetRotMatrix(&g_MagicBeamBasis);
    SetTransMatrix(&g_MagicBeamBasis);
    RotTransSV(&g_MagicHeadPos, &g_MagicHeadPos, &flag);
    RotMatrixYXZ(&g_MagicHeadRotation, &world);
    MulMatrix0(&g_MagicBeamBasis, &world, &world);
    ScaleMatrix(&world, &g_MagicHeadScale);
    world.t[0] = g_MagicHeadPos.vx;
    world.t[1] = g_MagicHeadPos.vy;
    world.t[2] = g_MagicHeadPos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicHead.color = g_MagicHeadLevel << 4;
    g_MagicHead.model = g_MagicHeadCoreModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicHead.model = g_MagicHeadGlowModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicHead.model = g_MagicHeadHaloModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&g_MagicHeadPos, 0x3000, 0);
    g_MagicHeadFlare.color.r = g_MagicHeadFlare.color.g = g_MagicHeadFlare.color.b = g_MagicHeadLevel * 20;
    g_MagicHeadFlare.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHeadFlare, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 3) {
            g_MagicHeadLevel--;
        }
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
