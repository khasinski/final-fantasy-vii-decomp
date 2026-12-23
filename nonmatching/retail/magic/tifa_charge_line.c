//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 len;
    s16 lenStep;
    s16 speed;
    s16 green;
    s16 pad14[2];
    s16 prevDist;
    s16 lastDist;
    s16 pad1C[2];
} TifaChargeLineEffect;

extern TifaChargeLineEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicChargeTarget;

void MagicDrawChargeLine(void) {
    VECTOR dir;
    SVECTOR tail;
    s32 p;
    s32 flag;
    TifaChargeLineEffect* effect = CURRENT_EFFECT;
    u32 color;
    LINE_G2* prim;
    s32 dist;
    s32 otz;

    dir.vx = g_MagicChargeTarget.vx - effect->pos.vx;
    dir.vy = g_MagicChargeTarget.vy - effect->pos.vy;
    dir.vz = g_MagicChargeTarget.vz - effect->pos.vz;
    dist = SquareRoot0(VectorNormal(&dir, &dir));
    tail.vx = effect->pos.vx + ((-effect->len * dir.vx) >> 12);
    tail.vy = effect->pos.vy + ((-effect->len * dir.vy) >> 12);
    tail.vz = effect->pos.vz + ((-effect->len * dir.vz) >> 12);
    color = ((effect->green + 0x38) << 8) | 0x200020;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    otz = RotTransPers(&effect->pos, (s32*)&prim->x0, &p, &flag);
    RotTransPers(&tail, (s32*)&prim->x1, &p, &flag);
    setlen(prim, 4);
    *(u32*)&prim->r0 = *(u32*)&prim->r1 = color;
    setcode(prim, 0x52);
    addPrim(&g_cDb->ot[otz >> 2], prim);
    prim++;
    g_MagicPrimBuffer = prim;

    effect->prevDist = effect->lastDist;
    effect->lastDist = dist;
    if (dist < 60 || effect->prevDist < (s16)dist || effect->len < 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += (effect->speed * dir.vx) >> 12;
        effect->pos.vy += (effect->speed * dir.vy) >> 12;
        effect->pos.vz += (effect->speed * dir.vz) >> 12;
        effect->green++;
        effect->len -= effect->lenStep;
        effect->lenStep += effect->lenStep >> 3;
        effect->frame++;
    }
}
