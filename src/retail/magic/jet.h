#ifndef RETAIL_MAGIC_JET_H
#define RETAIL_MAGIC_JET_H

#include "effect.h"

// A jet of water or oil that hits the target.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: target pos; of a jet: direction; of a drop: velocity
    s16 yaw; // of a jet: towards the target; nothing reads it
    s16 pad16;
    s16 length;
    s16 picture;
    s16 target;
    s16 pad1E;
} MagicJetEffect;

extern MagicJetEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSplash;
extern SpriteAnim* g_MagicSplashFrames[];

void MagicDrawSplash(void);
void MagicDrawDrop(void);
void MagicDrawJet(void);

#endif
