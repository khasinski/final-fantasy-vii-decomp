#ifndef RETAIL_MAGIC_TIFA_H
#define RETAIL_MAGIC_TIFA_H

#include "effect.h"

typedef struct {
    s32 head;
    s32 tail;
    s32 count;
    s32 capacity;
    s32 lastHead;
    s32 prevHead;
    s32 entries[48];
} TifaRingBuf;

typedef struct {
    u8* vertices;
    s32* model;
    u_long* ot;
    s32 otShift;
    void* prim;
    s32 flags;
    s32 tpageFlags;
    s32 opz;
    s32 pad20;
    s32 otz;
    s32 pad28;
    s32 flag;
    u32 color;
    SVECTOR center;
    u8 pad3C[0x10];
    SVECTOR v3;
    u8 pad54[0x20];
    s32 sxy0;
    s32 sxy1;
    s32 sxy2;
    u8 pad80[0x34];
    s32 centerSxy;
    s32 curOuterSxy;
    s32 prevOuterSxy;
    u8 padC0[0x8];
    s32 curInnerSxy;
    s32 prevInnerSxy;
} TifaDrawCtx;

// Standard PsyQ inline_c.h GTE far-color macro (RFC/GFC/BFC), not yet in include/psxsdk/inline_c.h.
#define gte_SetFarColor(r0, r1, r2)                                                                                    \
    __asm__ volatile("sll $12, %0, 4;"                                                                                 \
                     "sll $13, %1, 4;"                                                                                 \
                     "sll $14, %2, 4;"                                                                                 \
                     "ctc2 $12, $21;"                                                                                  \
                     "ctc2 $13, $22;"                                                                                  \
                     "ctc2 $14, $23"                                                                                   \
                     :                                                                                                 \
                     : "r"(r0), "r"(r1), "r"(r2)                                                                       \
                     : "$12", "$13", "$14")

extern SVECTOR g_MagicCircleVerts[];
extern SVECTOR g_MagicOuterRing[];
extern SVECTOR g_MagicInnerRing[];

extern s32 g_MagicCaster;

void BattleSpawnPartFlickerEffect(s32 actor);
void MagicTransformPoint(MATRIX* mat, SVECTOR* in, SVECTOR* out);
void MagicSpawnHandSparkles(s32 rightHand);
void MagicDrawHitBurstA(void);
void MagicDrawHitBurstB(void);
void MagicTifaFlashOrb(void);
void MagicDrawShockwave(void);
void MagicDrawMeteorRock(void);
void MagicDrawDomeExpand(void);
void MagicDrawRingExpand(void);
void MagicDrawRiseSpark(void);
void MagicDrawFlash(void);
void MagicTifaThrowTarget(void);
void MagicTifaKickSparks(void);
void MagicTifaDrawKickTrail(void);

#endif
