#ifndef RETAIL_MAGIC_LGIRL_H
#define RETAIL_MAGIC_LGIRL_H

#include "effect.h"
#include "attack_target.h"
#define TRAIL_CAPACITY 8
#include "trail.h"

// The frame of the girl from its quadCount on, read by bytes.
typedef struct {
    u8 quadCount;
    u8 pad1;
    struct {
        u8 pad0;
        u8 translucent; // bit 0; bit 8 of SpriteQuad.flags
        u8 pad2[18];
    } quads[1];
} MagicPicture;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;    // pad of a flying heart: how far it swings up and down, more in every frame
    SVECTOR center; // pad of a flying heart: its speed, which grows too
    s16 size;
    s16 growth; // of a flying heart: in every frame; of the one on a target: how large it gets
    s16 angle;
    s16 turn;
    s16 trail;
    s16 pad1E;
} MagicGirlEffect;

extern MagicGirlEffect g_BattleEffectSlots[];
extern MagicPicture g_MagicPicture;
extern MagicTrail g_MagicTrails[]; // of the flying heart: the copies behind it
extern s32 g_MagicTargets;
extern SVECTOR g_MagicSourcePos;

#endif
