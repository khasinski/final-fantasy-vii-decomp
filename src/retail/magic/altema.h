#ifndef MAGIC_ALTEMA_H
#define MAGIC_ALTEMA_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    union {
        struct {
            SVECTOR pos;
            SVECTOR velocity; // pad: size
            s16 pad14;
            s16 fading;
        } star;
        struct {
            SVECTOR pad4;
            s16 size;
            s16 depth;
            s16 x;
            s16 speed;
            s16 spacing;
            s16 last; // nothing follows it yet
        } ring;
        struct {
            SVECTOR pad4;
            s16 size;
            s16 growth;
            s16 pad10[2];
            s16 pad14;
            s16 pad16;
        } glow;
        struct {
            s32 color;
            s32 colorStep;
        } bands;
        struct {
            SVECTOR pad4;
            SVECTOR padC;
            s16 pad14;
            s16 next; // star of the pattern
        } main;
        s32 pad[7];
    } u;
} MagicAltemaEffect;

// Scratchpad work area for the bands that cover the screen
typedef struct {
    u_long* ot;
    s32 pad4;
    POLY_G4* prim;
    s32 padC[12];
    s32 height;
    s32 count;
    s32 color;
} MagicBandWork;

#define FLASH_FRAMES 32 // the light fills the screen, then it clears from the horizon outwards
#define HORIZON_Y -30 // of the stars, the rings and the glow

#define BAND_WORK ((MagicBandWork*)0x1F800000)

extern MagicAltemaEffect g_BattleEffectSlots[];

void MagicSelectPage(void);
void MagicDrawStar(void);
void MagicDrawRing(void);
void MagicDrawGlow(void);

#endif
