//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

#define FADE_OUT 85
#define FADE_FRAMES 8

// What the fighters looked like before the effect.
typedef struct {
    s16 blendAlpha;
    s16 pulsePhase;
    u8 r, g, b;
    u8 pad;
} MagicSavedColor;

extern CVECTOR g_MagicVeilColor; // cd: whether it is drawn
extern s16 g_MagicVeilLevel;
extern MagicSavedColor g_MagicSavedColors[NUM_BATTLE_ACTOR];
extern u8 g_BattleStageHideFlags;

void MagicDrawVeil(u8 r, u8 g, u8 b);
void MagicStartSuperFlare(void);

// Turns the stage and the fighters black for the time of the effect.
void MagicUpdateVeil(void) {
    MagicFlareEffect* effect;
    CVECTOR color;
    s32 alpha;
    s32 i;
    s32 frame; // or the level of the fade
    s16 level;

    if (g_MagicVeilColor.cd) {
        SetFarColor(g_MagicVeilColor.r, g_MagicVeilColor.g, g_MagicVeilColor.b);
        color.r = color.g = color.b = 0;
        DpqColor(&color, g_MagicVeilLevel, &color);
        g_MagicVeilColor.cd = 1;
        MagicDrawVeil(color.r, color.g, color.b);
        g_BattleStageHideFlags |= 7;
    } else {
        g_BattleStageHideFlags &= ~7;
    }
    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (effect->frame == 0) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_MagicSavedColors[i].blendAlpha = g_BattleModels[i].blendAlpha;
            g_MagicSavedColors[i].pulsePhase = g_BattleModels[i].pulsePhase;
            g_MagicSavedColors[i].r = g_BattleModels[i].colorR;
            g_MagicSavedColors[i].g = g_BattleModels[i].colorG;
            g_MagicSavedColors[i].b = g_BattleModels[i].colorB;
            g_BattleModels[i].specialFlags |= 1;
            g_BattleModels[i].blendAlpha = 0;
            g_BattleModels[i].colorR = g_BattleModels[i].colorG = g_BattleModels[i].colorB = 0;
        }
    }
    frame = effect->frame;
    if (frame < FADE_FRAMES) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            alpha = frame << 9;
            g_BattleModels[i].blendAlpha = alpha;
        }
    } else if (frame >= FADE_OUT) {
        alpha = 0x1000 - ((frame - FADE_OUT) << 9);
        if (alpha < 0) {
            alpha = 0;
        }
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleModels[i].blendAlpha = alpha;
        }
    }
    frame = effect->frame;
    if (frame < FADE_FRAMES) {
        level = frame << 9;
        if (level > 0x1000) {
            level = 0x1000;
        }
    } else if (frame >= FADE_OUT) {
        level = 0x1000 - ((frame - FADE_OUT) << 9);
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0x1000;
    }
    if (effect->frame == FADE_FRAMES) {
        BattleEffectRegister(MagicStartSuperFlare);
    }
    if (effect->frame >= FADE_OUT + FADE_FRAMES) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleModels[i].specialFlags &= ~1;
            g_BattleModels[i].blendAlpha = g_MagicSavedColors[i].blendAlpha;
            g_BattleModels[i].pulsePhase = g_MagicSavedColors[i].pulsePhase;
            g_BattleModels[i].colorR = g_MagicSavedColors[i].r;
            g_BattleModels[i].colorG = g_MagicSavedColors[i].g;
            g_BattleModels[i].colorB = g_MagicSavedColors[i].b;
        }
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}
