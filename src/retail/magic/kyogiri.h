#ifndef MAGIC_KYOGIRI_H
#define MAGIC_KYOGIRI_H

#include "effect.h"

#define CUT_FRAMES 37 // from the start of the attack to the burst of the cuts
#define FLASH_COUNT 8 // in the burst of a cut, one a frame
#define FLASH_FRAMES 8

typedef struct {
    s16 startFrame; // of a cut: when it was made. Of a flash: its place in the burst
    s16 frame;
    s16 target;
    s16 pad06;
    SVECTOR pos;
    SpriteAnim* frames;
    s16 depth;
    s16 pad16[5];
} MagicSlashEffect;

extern MagicSlashEffect g_BattleEffectSlots[];


#endif
