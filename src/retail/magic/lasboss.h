#ifndef RETAIL_MAGIC_LASBOSS_H
#define RETAIL_MAGIC_LASBOSS_H

#include "play_sound.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a burst: its rotation
    s16 angle;
    s16 pad16;
    s16 scale; // of the smoke: how far it is from the axis
    s16 smokeSize;
    s16 pad1C[2];
} MagicLasbossEffect;

#define SPARK_FRAMES 10 // from where it starts to the charge

extern MagicLasbossEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern s16 g_MagicTunnelScale;
extern s16 g_MagicTargets;
extern s16 g_MagicCameraScript[];
extern u8 g_BattleMenuLocked;

void MagicDrawFlash(void);
void MagicDrawSpark(void);
void MagicDrawBurst(void);
void MagicDrawCharge(void);
void MagicDrawSmoke(void);
void MagicDrawDust(void);
void MagicDrawBall(void);
void MagicDrawBeam(void);
void MagicDrawTunnel(void);
void MagicUpdateShake(void);
void MagicUpdateAttack(void);

#endif
