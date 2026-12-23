//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"
#include "weapon_model.h"

extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;

typedef struct {
    MATRIX matrix;
    VECTOR scale;
} MagicGlowWork;

extern SpriteRenderDesc g_MagicSmoke;
extern ModelRenderDesc g_MagicGlow;
extern MATRIX g_MagicGlowPlace;
extern MagicGlowWork* g_MagicGlowWork;

void MagicDrawFlash(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x5000, 0);
    g_MagicFlash.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Dark smoke that rises from the ground.
void MagicDrawSmoke(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix;
    s32 depth;

    matrix = BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicSmoke.frameIndex = effect->frame;
    depth = matrix->t[2];
    if (depth > 0) {
        BattleAddDrawModePrim(&g_cDb->ot[depth >> 4], BLEND_ADD);
        g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_BattlePrim);
    }
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSplashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->pos.vy -= effect->velocity.vy;
        }
    }
}

// Grows and fades on the caster.
void MagicDrawGlow(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    s32 amount;

    amount = effect->frame * 0x1000 / 10;
    g_MagicGlowWork->scale.vx = g_MagicGlowWork->scale.vy = g_MagicGlowWork->scale.vz = amount * 0x3000 >> 12;
    g_MagicGlow.color = amount;
    CompMatrix(&g_BattleWeaponModels[g_MagicCaster].bones[0].m, &g_MagicGlowPlace, &g_MagicGlowWork->matrix);
    ScaleMatrix(&g_MagicGlowWork->matrix, &g_MagicGlowWork->scale);
    SetRotMatrix(&g_MagicGlowWork->matrix);
    SetTransMatrix(&g_MagicGlowWork->matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlow, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
