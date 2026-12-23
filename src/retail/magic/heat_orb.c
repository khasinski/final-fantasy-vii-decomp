//! PSYQ=3.3 CC1=2.6.3

#include "heat.h"

extern s16 g_MagicFlashLevel;
extern s16 g_MagicOrbLevel;
extern ModelRenderDesc g_MagicOrb;
extern s32 g_MagicOrbCoreModel[];
extern s32* g_MagicOrbModels[];
extern SpriteRenderDesc g_MagicOrbGlow;
extern VECTOR g_MagicOrbScale;

#ifndef HEAT_FLASH
#define HEAT_FLASH(level) level, 0, 0
#endif

// Tint the screen for 32 frames.
void MagicUpdateFlash(void) {
    MagicHeatEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_BattlePrim = BattleAddScreenFlash(HEAT_FLASH(g_MagicFlashLevel));
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            g_MagicFlashLevel += 15;
        }
        if (effect->frame >= 17) {
            g_MagicFlashLevel -= 15;
        }
        if (++effect->frame == 32) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The growing orb: a dark core, an animated shell and a glow. It shakes the camera.
void MagicDrawOrb(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR rotation;
    MagicHeatEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    rotation.vx = rotation.vz = 0;
    rotation.vy = 0;
    RotMatrix(&rotation, &world);
    g_MagicOrbScale.vx = g_MagicOrbScale.vy = g_MagicOrbScale.vz = effect->frame << 10;
    ScaleMatrix(&world, &g_MagicOrbScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicOrb.model = g_MagicOrbCoreModel;
    g_MagicOrb.flags = MODEL_DEPTH_CUE | MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicOrb.color = 0x1000 - g_MagicOrbLevel * 128;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicOrb, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicOrb.model = g_MagicOrbModels[(s16)(effect->frame % 10)];
    g_MagicOrb.flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicOrb.color = g_MagicOrbLevel * 8;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicOrb, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicOrbGlow.color.r = g_MagicOrbGlow.color.g = g_MagicOrbGlow.color.b = g_MagicOrbLevel * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicOrbGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        g_BattleCameraTarget.vy += 32 - effect->frame % 2 * 64;
        if (effect->frame >= 15) {
            g_MagicOrbLevel--;
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
