//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[8];
    s32 param;
    void* model;
    s16 flags;
    s16 pad1E;
} KnightModelEffect;

extern KnightModelEffect g_BattleEffectSlots[];

void MagicDrawKnightModel(void);

void MagicSpawnKnightModel(void* model, s32 flags, s32 param) {
    KnightModelEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawKnightModel)];

    effect->model = model;
    effect->flags = flags;
    effect->param = param;
}
