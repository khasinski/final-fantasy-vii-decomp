//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicOdinEffect;

// A DR_MOVE: copies a part of the video memory.
typedef struct {
    O_TAG;
    u_long code[2];
    s16 fromX;
    s16 fromY;
    RECT to;
} MagicMovePrim;

// The library function sets the length and the commands only, and takes nothing else.
#define SET_MOVE_PRIM(prim) ((void (*)(MagicMovePrim*))SetDrawMove)(prim)

extern MagicOdinEffect g_BattleEffectSlots[];
extern MagicMovePrim g_MagicPaletteMove;
extern u16 g_MagicPicture[0x800];

// Grey and inverted.
void MagicInvertPicture(void) {
    s32 i;
    u16 mask;
    u16 r;
    u16 g;
    u16 b;
    s32 level;
    u16 grey;

    for (i = 0; i < 0x800; i++) {
        mask = g_MagicPicture[i] & 0x8000;
        r = g_MagicPicture[i] & 0x1F;
        g = (g_MagicPicture[i] >> 5) & 0x1F;
        b = (g_MagicPicture[i] >> 10) & 0x1F;
        grey = level = (r * 3 + g * 4 + b + 4) / 8;
        if (grey != 0) {
            grey = 0x1F - level;
        } else if (mask) {
            grey = 0x1F;
        }
        g_MagicPicture[i] = grey | (mask | (grey << 10) | (grey << 5));
    }
}

// The stage turns white for six frames. The palette of the sky changes with it.
void MagicDrawFlash(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_BattleStageFarColor.r = 0x80;
        g_BattleStageFarColor.g = 0x80;
        g_BattleStageFarColor.b = 0x80;
        g_BattleStageFade = 0x1000;
        SET_MOVE_PRIM(&g_MagicPaletteMove);
        g_MagicPaletteMove.to.x = 0x140;
        g_MagicPaletteMove.to.y = 0x1F8;
        g_MagicPaletteMove.to.w = 0x100;
        g_MagicPaletteMove.to.h = 8;
        g_MagicPaletteMove.fromX = 0x300;
        g_MagicPaletteMove.fromY = 8;
        AddPrim(&g_cDb->otFront[1], &g_MagicPaletteMove);
    } else if (effect->frame == 6) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        g_BattleStageFade = 0x800;
        SET_MOVE_PRIM(&g_MagicPaletteMove);
        g_MagicPaletteMove.to.x = 0x140;
        g_MagicPaletteMove.to.y = 0x1F8;
        g_MagicPaletteMove.to.w = 0x100;
        g_MagicPaletteMove.to.h = 8;
        g_MagicPaletteMove.fromX = 0x300;
        g_MagicPaletteMove.fromY = 0;
        AddPrim(&g_cDb->otFront[1], &g_MagicPaletteMove);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
