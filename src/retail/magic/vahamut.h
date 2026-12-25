#ifndef RETAIL_MAGIC_VAHAMUT_H
#define RETAIL_MAGIC_VAHAMUT_H

#include "effect.h"
#include "summon_camera.h"
#include "view.h"

// The summon Bahamut.

// The slot of the parts of the effect, all but the lines of the charge
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 growth;
    MATRIX* matrix; // of a halo: the place of the beam, pos.vz is how far along it
    s16 pad1C[2];
} VahamutEffect;

// A place in the scratchpad; the offset is in bytes, that of getScratchAddr() in words.
#define SCRATCH(type, offset) ((type*)(0x1F800000 + (offset)))

extern VahamutEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern MATRIX g_MagicPlace; // of the whole scene on the battlefield
extern SVECTOR g_MagicMouth;

// Parts that the scene starts
void MagicSpawnClouds(void);
void MagicDrawSky(void);
void MagicDrawPillar(void);
void MagicDrawCharge(void);
void MagicSpawnChargeLines(void);
void MagicDrawBeam(void);
void MagicSpawnBlasts(void);
void MagicDrawBurstSphere(void);
void MagicDrawRing(void);
void MagicDrawGlow(void);

#endif
