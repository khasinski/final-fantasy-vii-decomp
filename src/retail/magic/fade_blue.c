//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef FADE_COLOR
#define FADE_COLOR 0, 0, g_MagicFadeLevel
#define FADE_STAGE // the stage goes black along with the flash
#endif

typedef struct {
    s16 startFrame;
    u8 pad[30];
} MagicFadeEffect;

extern MagicFadeEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_MagicFadeLevel;
extern s16 g_MagicFadeStep;

s32 BattleEffectRegister(void (*callback)(void));
u_long* BattleAddScreenFlash(); // called without a prototype
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);

// Runs from MagicFadeIn until MagicFadeOut has brought the level back to zero.
void MagicDrawFade(void) {
    MagicFadeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_BattlePrim = BattleAddScreenFlash(FADE_COLOR);
    if (!g_BattlePaused) {
        g_MagicFadeLevel += g_MagicFadeStep;
        if (g_MagicFadeLevel == 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicFadeIn(s16 frames) {
    g_MagicFadeLevel = 0;
    g_MagicFadeStep = 255 / frames;
    BattleEffectRegister(MagicDrawFade);
#ifdef FADE_STAGE
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(4096, 15);
#endif
}

void MagicFadeOut(s16 frames) {
    g_MagicFadeLevel = 255;
    g_MagicFadeStep = -(255 / frames);
#ifdef FADE_STAGE
    BattleFixedPointRampUpdateInit(0, 15);
#endif
}
