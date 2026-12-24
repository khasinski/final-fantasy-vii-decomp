#ifndef RETAIL_MAGIC_MATRA_H
#define RETAIL_MAGIC_MATRA_H

#include "effect.h"
#include "tube.h"
#include <psxsdk/inline_c.h>

// Matra Magic: a swarm of missiles that leave one after another, spread out and home in.
#ifndef MISSILE_COUNT
#define MISSILE_COUNT 28
#define MISSILE_TRAIL 6
#define MISSILE_UNUSED 6
#endif
#define MISSILES_PER_TARGET 8
#define TARGET_MAX_RADIUS 1266
#define CASTER_MAX_RADIUS 1900

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // of a missile: its index, then whether it is heard
    s16 size;
    s16 pad0E[3];
    s16 next; // missile to launch
    s16 pad16[5];
} MagicMatraEffect;

typedef enum {
    MISSILE_FREE = -1,
    MISSILE_LAUNCH,
    MISSILE_RISE,
    MISSILE_AIM,
    MISSILE_HOME,
    MISSILE_HIT,
    MISSILE_FADE,
    MISSILE_END,
    MISSILE_PAUSED = 99
} MagicMissileState;

// Of the attack
enum {
    MATRA_LAUNCH,    // one missile a frame
    MATRA_NEW_ORDER, // draws lots for the order of the targets in the next round
    MATRA_END
};

typedef struct {
    s32 state;
    s32 speed;
    s32 swing;
    s32 acceleration;
    s32 swingGrowth;
    s32 distance; // to the goal, squared
    s32 held; // of Reazer: frames since the bolt was made to linger
    s32 pad1C[2];
    SVECTOR pos;
    SVECTOR goal; // pad holds the radius of the target
    SVECTOR hit;
    VECTOR direction; // pad holds the phase of the swing
    VECTOR side;      // pad holds the speed of the phase
    VECTOR aim;       // pad holds how fast that slows down
    s32 reach; // how near the goal it counts as a hit, squared
    s32 write;
    s32 read;
    SVECTOR trail[MISSILE_TRAIL]; // pad marks the points in use
    SVECTOR unused[MISSILE_UNUSED];
} MagicMissile;

typedef struct {
    s32 target;
    SVECTOR pos; // pad holds the radius
    s32 launched;
    s32 pad10;
} MagicMatraTarget;

extern MagicMatraEffect g_BattleEffectSlots[];
extern s32 g_MagicMissileModel[];
extern VECTOR g_MagicForward;
extern VECTOR g_MagicCasterForward;
extern SpriteRenderDesc g_MagicBlast;
extern s32 g_MagicTargetCount;
extern s32 g_MagicCaster;
extern s32 g_MagicEndFrame;
extern SVECTOR g_MagicOrigin;
extern s16 g_MagicOriginSize;
extern s16 g_MagicMissileSize;
extern s16 g_MagicHitCount; // these two are only cleared here, Reazer counts with them
extern s16 g_MagicHeldCount;
extern MagicMissile g_MagicMissiles[MISSILE_COUNT];
extern MagicMatraTarget g_MagicMatraTargets[6];
extern s32 g_MagicOrder[6];
extern s32 g_MagicOrderIndex;
extern s32 g_MagicPhase;

void MagicDrawMissile(MagicTubeWork* work);

void MagicDrawBlast(void);
void MagicUpdateMissile(void);

#endif
