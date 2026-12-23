#ifndef MAGIC_GRENADE_H
#define MAGIC_GRENADE_H

#include "effect.h"

// The grenade goes off: a flash, a dome of fire that swells and spins, splinters and smoke.
typedef struct {
    s16 startFrame; // of a splinter: its picture
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the dome: its angles
    u8 angleX;        // of a splinter
    u8 angleY;
    u8 angleZ;
    u8 pad17;
    s8 spinX;
    s8 spinY;
    s8 spinZ;
    u8 pad1B;
    s16 scale;
    s16 pad1E;
} MagicGrenadeEffect;

extern MagicGrenadeEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

#endif
