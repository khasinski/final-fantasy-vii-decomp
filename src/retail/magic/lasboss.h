#ifndef RETAIL_MAGIC_LASBOSS_H
#define RETAIL_MAGIC_LASBOSS_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a burst: its rotation
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicRiseEffect;

extern MagicRiseEffect g_BattleEffectSlots[];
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
