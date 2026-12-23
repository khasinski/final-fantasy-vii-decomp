//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern SpriteRenderDesc g_MagicSplash;
extern SpriteAnim g_MagicSplashFrames;
extern s16 g_MagicFlashFrames[]; // when to flash, up to -1
extern TILE g_MagicFlashTiles[2];
extern s32 g_MagicFlashBuffer;
extern s32 g_MagicFlashLevel;
extern s16 g_BattleProjection;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

void MagicDrawSplash(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;

    MagicSetSpriteMatrix(&effect->pos, effect->scale, -(effect->scale * 16) >> 9);
    g_MagicSplash.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicSplashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->rotation.vx;
        effect->pos.vy += effect->rotation.vy;
        effect->pos.vz += effect->rotation.vz;
        effect->rotation.vx = (effect->rotation.vx * 7) >> 3;
        effect->rotation.vy -= 15;
        effect->rotation.vz = (effect->rotation.vz * 7) >> 3;
    }
}

// The start frame counts the flashes.
void MagicDrawLightning(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 next = g_MagicFlashFrames[effect->startFrame];

    if (next == -1) {
        if (g_MagicFlashLevel == 0) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    } else if (effect->frame == next) {
        g_MagicFlashLevel = 0xFFFF;
        effect->startFrame++;
    }
    if (g_MagicFlashLevel != 0) {
        g_MagicFlashTiles[g_MagicFlashBuffer].r0 = g_MagicFlashTiles[g_MagicFlashBuffer].g0 =
            g_MagicFlashTiles[g_MagicFlashBuffer].b0 = g_MagicFlashLevel >> 8;
        AddPrim(&g_cDb->otFront[1], &g_MagicFlashTiles[g_MagicFlashBuffer]);
        g_MagicFlashBuffer ^= 1;
        g_MagicFlashLevel -= 0x8000;
        if (g_MagicFlashLevel < 0) {
            g_MagicFlashLevel = 0;
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// To white and back.
void MagicUpdateFade(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 level;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 15) {
        frame = (frame << 12) / 15;
        level = ((frame * -0x1FF0) >> 12) + 0xFF0;
    } else {
        frame -= 15;
        if (frame < 10) {
            level = -0x1000;
        } else {
            frame -= 10;
            if (frame < 40) {
                frame = (frame << 12) / 40;
                level = ((frame << 12) >> 12) - 0x1000;
            } else {
                SET_STAGE_FADE(0);
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    if (level > 0) {
        g_BattleStageFarColor.r = 16;
        g_BattleStageFarColor.g = 16;
        g_BattleStageFarColor.b = 0;
        SET_STAGE_FADE(level);
    } else {
        g_BattleStageFarColor.r = 255;
        g_BattleStageFarColor.g = 255;
        g_BattleStageFarColor.b = 255;
        SET_STAGE_FADE(-level);
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

