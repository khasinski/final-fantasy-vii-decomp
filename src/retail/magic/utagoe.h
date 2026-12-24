#ifndef MAGIC_UTAGOE_H
#define MAGIC_UTAGOE_H

#include "effect.h"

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

// Where the notes fly to: a box around the targets.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 bottom; // of the box, below pos
    s16 height;
    s16 scale;
    s16 pad16[5];
} MagicSongEffect;

extern MagicNoteEffect g_BattleEffectSlots[];

void MagicDrawNote(void);

#endif
