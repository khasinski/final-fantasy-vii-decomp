#ifndef RETAIL_MAGIC_SATAN_H
#define RETAIL_MAGIC_SATAN_H

#include "effect.h"

typedef struct {
    s32 head;
    s32 tail;
    s32 count;
    s32 items[8];
} SatanQueue;

typedef struct {
    s32 flags;
    u8 pad04[148];
} SatanRibbon;

typedef struct {
    void* model;
    u_long* ot;
    s32 shift;
    void* prim;
    s32 flag;
} SatanTerrainDrawDesc;

extern s32 g_dbIndex;
extern u8 g_BattleMenuLocked;
extern SatanQueue g_MagicQueues[8];
extern s32 g_MagicRibbonCount;
extern SatanRibbon g_MagicRibbons[8];
extern u8 g_MagicTerrainModel[];
extern SVECTOR g_MagicTerrainVerts[309];
extern void* g_MagicPrim;
extern void* g_MagicFlipSlot;
extern s32 g_MagicTargetMask;
extern s32 g_MagicCasterIndex;
extern s32 g_MagicFlags;
extern u8 g_MagicPrimBuf0[];
extern u8 g_MagicPrimBuf1[];
extern u8 g_MagicTimData[];
extern u8 g_MagicTmdData[];
extern u8 g_MagicTmdHeader[];

extern void* MagicDrawTerrainCustom(SatanTerrainDrawDesc* desc);
extern void MagicInitSatanScene(void);
extern void MagicWaitSatanFlag(void);
extern void MagicFlipSatanPage(void);

#endif
