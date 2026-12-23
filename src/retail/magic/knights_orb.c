//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

typedef struct {
    s16 index;
    s16 frame;
    s16 pad04[4];
    s16 angle;
    s16 pad0E[9];
} KnightOrbEffect;

extern KnightOrbEffect g_BattleEffectSlots[];
extern KnightOrbEffect* g_MagicKnightOrbs[];

void MagicUpdateKnightOrb(void);

void MagicSpawnKnightOrb(s32 index) {
    KnightOrbEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateKnightOrb)];

    effect->index = index;
    effect->angle = rand() & 0xFFF;
    g_MagicKnightOrbs[index] = effect;
}

void MagicRelativeMatrix(MATRIX* base, MATRIX* target, MATRIX* out) {
    out->t[0] = target->t[0] - base->t[0];
    out->t[1] = target->t[1] - base->t[1];
    out->t[2] = target->t[2] - base->t[2];
    TransposeMatrix(base, out);
    ApplyMatrixLV(out, (VECTOR*)out->t, (VECTOR*)out->t);
    MulMatrix2(target, out);
}
