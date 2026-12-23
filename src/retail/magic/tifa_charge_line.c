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
extern SVECTOR g_MagicTifaChargePos;

// A streak that flies into the charging fist and shrinks on the way.
void MagicDrawChargeLine(void) {
    VECTOR dir;
    SVECTOR tail;
    TifaChargeLineEffect* effect = CURRENT_EFFECT;
    s32 dist;
    LINE_G2* prim;
    long depthCue;
    long flag;
    s32 depth;
    s32 color;

    dir.vx = g_MagicTifaChargePos.vx - effect->pos.vx;
    dir.vy = g_MagicTifaChargePos.vy - effect->pos.vy;
    dir.vz = g_MagicTifaChargePos.vz - effect->pos.vz;
    dist = SquareRoot0(VectorNormal(&dir, &dir));
    tail.vx = effect->pos.vx + ((-effect->len * dir.vx) >> 12);
    tail.vy = effect->pos.vy + ((-effect->len * dir.vy) >> 12);
    tail.vz = effect->pos.vz + ((-effect->len * dir.vz) >> 12);
    color = ((effect->green + 0x38) << 8) | 0x200020;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    depth = RotTransPers(&effect->pos, (long*)&prim->x0, &depthCue, &flag);
    RotTransPers(&tail, (long*)&prim->x1, &depthCue, &flag);
    *(s32*)&prim->r1 = color;
    *(s32*)&prim->r0 = color;
    setLineG2(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[depth >> 2], prim);
    prim++;
    g_MagicPrimBuffer = prim;

    effect->prevDist = effect->lastDist;
    effect->lastDist = dist;
    if (dist < 60 || effect->prevDist < effect->lastDist || effect->len < 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += (effect->speed * dir.vx) >> 12;
        effect->pos.vy += (effect->speed * dir.vy) >> 12;
        effect->pos.vz += (effect->speed * dir.vz) >> 12;
        effect->len -= effect->lenStep;
        effect->lenStep += effect->lenStep >> 3;
        effect->green++;
        effect->frame++;
    }
}
