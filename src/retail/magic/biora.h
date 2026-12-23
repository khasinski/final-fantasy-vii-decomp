#ifndef RETAIL_MAGIC_BIORA_H
#define RETAIL_MAGIC_BIORA_H

#include "effect.h"

typedef struct {
    s16 startFrame; // of a blob: which of the models it is
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    s16 size;
    s16 speed;
    s16 pad14[6];
} MagicBioraEffect;

#define BLOB_COUNT 4

typedef struct {
    s32 vertexSize; // bytes
    SVECTOR vertices[1];
} MagicBlobModel;

extern MagicBioraEffect g_BattleEffectSlots[];
extern MagicBlobModel* g_MagicBlobModels[BLOB_COUNT];
extern MagicBlobModel* g_MagicBlobShapes[BLOB_COUNT];

#endif
