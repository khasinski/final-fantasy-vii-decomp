#ifndef MAGIC_HADO_H
#define MAGIC_HADO_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad[5];
    s16 caster;
} MagicHadoEffect;

#ifndef HADO_BONE
#define HADO_BONE 8 // where the caster gathers the energy
#endif

#define VOLLEY_SPEED 600

extern MagicHadoEffect g_BattleEffectSlots[];
extern MagicHadoEffect g_BattleDetachedSlots[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter; // the middle of the targets
extern MATRIX g_MagicBurstBasis;
extern u_long g_MagicTexture[];

void MagicGetTargetCenter(s16 mask, SVECTOR* center);
void MagicUpdateHado(void);
void MagicDrawBurst(void);
void MagicDrawGlow(void);
void MagicDrawPlume(void);
void MagicDrawVolley(void);
void MagicDrawFlare(void);
void MagicDrawDrift(void);

#endif
