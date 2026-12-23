//! PSYQ=3.5
#include "ifleet.h"

#define SCRATCH_MAT ((MATRIX*)0x1F800000)

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 scaleX;
    s16 scaleY;
    s16 pad10[8];
} IfleetFlameEffect;

extern IfleetFlameEffect g_BattleEffectSlots[];

void MagicDrawIfleetFlame(void) {
    IfleetFlameEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicFlameMat.t[0] = slot->pos.vx;
    g_MagicFlameMat.t[1] = 0;
    g_MagicFlameMat.t[2] = slot->pos.vz;
    g_MagicFlameMat.m[2][0] = slot->scaleX;
    g_MagicFlameMat.m[1][1] = slot->scaleY;
    CompMatrix(&g_MagicView, &g_MagicFlameMat, SCRATCH_MAT);
    SetRotMatrix(SCRATCH_MAT);
    SetTransMatrix(SCRATCH_MAT);
    g_MagicFlameDesc.anim = g_MagicFlameAnims[(s16)(slot->frame % 9)];
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicFlameDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 9) {
            slot->state = -1;
        }
    }
}

void MagicSpawnIfleetFlames(void) {
    IfleetFlameEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    IfleetFlameEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIfleetFlame)];
            child->pos.vx = rand() % 6000 - 3000;
            child->pos.vz = rand() % 10000;
            child->scaleX = rand() % 0x1000 + 0x1800;
            child->scaleY = rand() % 0x1000 + 0x1800;
        }
        slot->frame++;
        if (slot->frame >= 6) {
            slot->state = -1;
        }
    }
}
