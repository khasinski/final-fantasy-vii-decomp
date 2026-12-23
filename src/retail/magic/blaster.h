#ifndef RETAIL_MAGIC_BLASTER_H
#define RETAIL_MAGIC_BLASTER_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBurstBasis; // the third axis points at the target
extern void* g_BattlePrim;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void MagicDrawPuff(void);
void MagicDrawShell(void);
void MagicDrawCore(void);
void MagicDrawHit(void);
void MagicDrawSmoke(void);
void MagicDrawBeam(void);
void MagicDrawBeamHead(void);
void MagicDrawBlast(void);
void MagicDrawBurst(void);

#endif
