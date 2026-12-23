//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicSkyEffect;

#define SCRATCH(type, offset) ((type*)(0x1F800000 + offset))

extern MagicSkyEffect g_BattleEffectSlots[];
extern MATRIX g_MagicPlace;

void MagicDrawBlast(void);

// vahamut 0x2238. Not matching: the original tests the budget before the first pass and has a larger frame.
void MagicSpawnBlasts(void) {
    MagicSkyEffect* effect = CURRENT_EFFECT;
    SVECTOR* pos;
    VECTOR* view;
    s32* flag;
    MagicSkyEffect* blast;
    s32 budget;

    if (!g_BattlePaused) {
        pos = SCRATCH(SVECTOR, 0);
        view = SCRATCH(VECTOR, 8);
        flag = SCRATCH(s32, 0x18);
        SetRotMatrix(&g_MagicPlace);
        SetTransMatrix(&g_MagicPlace);
        budget = 0x200;
        while (budget >= 0x100) {
            budget -= 0x100;
            blast = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
            pos->vx = rand() % 8000 - 4000;
            pos->vy = rand() % 4000 - 4000;
            pos->vz = rand() % 10000 + 5000;
            RotTrans(pos, view, flag);
            blast->pos.vx = view->vx;
            blast->pos.vy = view->vy;
            blast->pos.vz = view->vz;
            blast->scale = rand() % 0x3800 + 0x3000;
        }
        if (++effect->frame >= 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
