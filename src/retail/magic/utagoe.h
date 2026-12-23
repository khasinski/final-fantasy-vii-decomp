#ifndef MAGIC_UTAGOE_H
#define MAGIC_UTAGOE_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: how far the note is off its path
    SVECTOR velocity; // pad: speed of the swing
    s16 scale;
    s16 growth;
    s16 swing;
    s16 angle;
    s16 pad1C[2];
} MagicNoteEffect;

// Where the notes come from: a box around the targets.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 rise;
    s16 height;
    s16 scale;
    s16 pad16[5];
} MagicSongEffect;

extern MagicNoteEffect g_BattleEffectSlots[];

void MagicDrawNote(void);

#endif
