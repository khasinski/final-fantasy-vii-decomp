#ifndef MAGIC_BIO_H
#define MAGIC_BIO_H

#include "effect.h"

// One layout for the tasks of bio, biora, bioga1 and bioga2.
typedef struct {
    s16 startFrame; // of a blob or a layer of gas: which of the models it is
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    s16 size;
    s16 speed;
    s16 pad14[6];
} MagicBioEffect;

// The head of a model whose vertices the code moves.
typedef struct {
    s32 vertexSize; // bytes
    SVECTOR vertices[1];
} MagicBlobModel;

extern MagicBioEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBubble;
extern SpriteRenderDesc g_MagicSplash;

void MagicDrawBubble(void);
void MagicDrawSplash(void);

#endif
