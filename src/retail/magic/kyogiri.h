#ifndef MAGIC_KYOGIRI_H
#define MAGIC_KYOGIRI_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define CUT_FRAMES 37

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

void MagicDrawFlash(void);
void MagicDrawCut(void);

#endif
