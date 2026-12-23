#ifndef RETAIL_MAGIC_REAZER_H
#define RETAIL_MAGIC_REAZER_H

#include "effect.h"

typedef struct {
    s32 pad00[2];
    s32 otz0;
    s32 pad0C[13];
    u_long xy0[4];
    u_long xy1[4];
    s32 otz1;
    CVECTOR baseColor;
    CVECTOR color0;
    CVECTOR color1;
} ReazerBeamState;

extern void* g_MagicPrim;
extern void* g_MagicFlipSlot;
extern s32 g_MagicTargetIndex;
extern s32 g_MagicCasterIndex;
extern s32 g_MagicPhase;
extern SVECTOR g_MagicCasterPos;
extern s16 g_MagicCasterRadius;
extern s16 g_MagicBeamTimer0;
extern s16 g_MagicBeamTimer1;
extern u8 g_MagicTimData[];

extern void MagicDrawBeamCore(void);
extern void MagicSetupBeam(void);
extern void MagicFlipReazerPage(void);

#endif
