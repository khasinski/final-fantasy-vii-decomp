#ifndef RETAIL_MAGIC_LGIRL_H
#define RETAIL_MAGIC_LGIRL_H

#include "effect.h"

#define TARGET_COUNT 10

// One picture of a sprite, whose parts can each be drawn translucent.
typedef struct {
    u8 partCount;
    u8 pad1;
    struct {
        u8 pad0;
        u8 translucent; // bit 0
        u8 pad2[18];
    } parts[1];
} MagicPicture;

// The last points of a trail, in a ring.
typedef struct {
    s32 write;
    s32 read;
    s32 count;
    s32 length;
    s32 last;
    s32 previous;
    SVECTOR* points[8];
} MagicTrail;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;    // pad of a kiss: how far it swings up and down, more in every frame
    SVECTOR center; // pad of a kiss: its speed, which grows too
    s16 size;
    s16 growth; // of a ring: how large it gets
    s16 angle;
    s16 turn;
    s16 trail;
    s16 pad1E;
} MagicGirlEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicGirlEffect g_BattleEffectSlots[];
extern MagicPicture g_MagicPicture;
extern MagicTrail g_MagicTrails[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicSourcePos;

void MagicDrawGlow(void);
void MagicDrawKiss(void);

#endif
