#ifndef RETAIL_MAGIC_SATAN_H
#define RETAIL_MAGIC_SATAN_H

#include "effect.h"

#define SATAN_SPIRITS 8
#define SATAN_TRAIL_LENGTH 8

// The last positions of a spirit.
typedef struct {
    s32 head;
    s32 tail;
    s32 count;
    SVECTOR* items[SATAN_TRAIL_LENGTH];
} SatanQueue;

// The way of one spirit, in the space of the scene.
typedef struct {
    s32 frame; // when it starts, -1 when it has
    SVECTOR start;
    SVECTOR target;
    SVECTOR secondTarget;
    VECTOR direction;
    s32 maxTurn;
    s32 speed;
    s32 secondMaxTurn;
} SatanPath;

#define SPIRIT_ARRIVED 0x80000000
#define SPIRIT_NEAR 0x40000000
#define SPIRIT_FREE_ROLL 0x10000000
#define SPIRIT_LIMIT_TURN 0x04000000

// Something that flies to its target in a curve.
typedef struct {
    s32 flags;
    SVECTOR pos;
    SVECTOR lastPos;
    VECTOR direction;
    s32 pad24[4];
    SVECTOR target;
    VECTOR toTarget;
    s32 maxTurn;
    s32 turn;
    s32 wantedTurn;
    s32 speed;
    s32 lastSpeed;
    s32 distance;
    s32 nearDistance;
    VECTOR front; // of the model
    MATRIX rotation;
} SatanSpirit;

// The entry of g_BattleEffectSlots and g_BattleDetachedSlots as the functions of the scene use it.
typedef struct {
    s16 state;
    s16 frame;
    SVECTOR center;
    s16 scale;
    s16 path; // of the spirit; for the glow the growth of its scale
    s16 pad10[2];
    s16 phase;
    s16 timer; // in the phase; for a spirit its number
    s16 pad18[4];
} SatanEffect;

typedef struct {
    void* model;
    u_long* ot;
    s32 shift;
    void* prim;
    s32 flag;
} SatanTerrainDrawDesc;

extern s32 g_dbIndex;
extern u8 g_BattleMenuLocked;
extern SatanQueue g_MagicQueues[SATAN_SPIRITS];
extern s32 g_MagicSpiritCount;
extern SatanSpirit g_MagicSpirits[SATAN_SPIRITS];
extern u8 g_MagicTerrainModel[];
extern SVECTOR g_MagicTerrainVerts[309];
extern void* g_MagicPrim;
extern void* g_MagicFlipSlot;
extern s32 g_MagicTargetMask;
extern s32 g_MagicCasterIndex;
// Flags of the scene, for g_MagicFlags. The camera and the functions that wait see them too.
#define SCENE_LEAVE 0x2             // the camera has come to its end
#define SCENE_FIRST_PART 0x40       // the first part is over, the battle may start the second
#define SCENE_SECOND_PART 0x80      // everything is over
#define SCENE_ENDING 0x10000000     // the ground has broken up
#define SCENE_ON_CASTER 0x20000000  // the ground stays as it is
#define SCENE_FLASHED 0x40000000    // the light of the glows covers everything
#define SCENE_DONE 0x80000000       // no more pages to flip
extern s32 g_MagicFlags;
extern u8 g_MagicPrimBuf0[];
extern u8 g_MagicPrimBuf1[];
extern u8 g_MagicTimData[];
extern u8 g_MagicTmdData[];
extern u8 g_MagicTmdHeader[];

extern s32 g_MagicSceneFlipped; // the caster stands on the side of the enemies

extern void MagicMoveSpirit(SatanSpirit* spirit);
extern void MagicPushQueue(SatanQueue* queue, SVECTOR* item);
extern void MagicThrowSpirits(void);
extern void MagicDrawGlows(void);
extern void MagicRenderGround(RECT* rect);
extern void* MagicDrawTerrainCustom(SatanTerrainDrawDesc* desc);
extern void MagicInitSatanScene(void);
extern void MagicWaitSatanFlag(void);
extern void MagicFlipSatanPage(void);

#endif
