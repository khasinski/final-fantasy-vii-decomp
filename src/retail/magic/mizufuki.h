#ifndef MAGIC_MIZUFUKI_H
#define MAGIC_MIZUFUKI_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 unused; // set, but nothing reads it
    s16 type; // or the place of a sprite in the jet, which gives its size
    s16 target; // of a sprite in the jet: its number in the frame
    s16 pad1E;
} MagicWaterEffect;

#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define SPRAY_COUNT 10
#define SPRAY_FRAMES 10
#define FOAM_FRAMES 16
#define DROP_FRAMES 20
#define FOUNTAIN_FRAMES 45
#define JET_FRAMES 70
#define JET_SPRITE_FRAMES 20 // at most
#define JET_SPRITES 8        // a frame

extern MagicWaterEffect g_BattleEffectSlots[];
extern MagicWaterEffect g_BattleDetachedSlots[];

void MagicDrawSplash(void);

void MagicDrawSpray(void);
void MagicDrawStream(void);
void MagicDrawFoam(void);
void MagicDrawDrop(void);

#endif
