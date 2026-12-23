//! PSYQ=3.3 CC1=2.6.3
#include "goblinp.h"

// Work area in the scratchpad.
typedef struct {
    s32 unused;
    s32 p;
    s32 otz;
    s32 flag;
    CVECTOR head;
    CVECTOR tail;
    CVECTOR fadedHead;
    CVECTOR fadedTail;
    SVECTOR end;
} MagicSparkWork;

void DpqColor(CVECTOR* in, s32 p, CVECTOR* out);

// One burst of sparks: lines that fade to black.
void MagicDrawSparks(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    MagicSparkWork* work;
    SVECTOR unused[2]; // the original reserves this space
    LINE_G2* prim;
    s32 fade;
    s32 index;
    s32 i;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    work = (MagicSparkWork*)0x1F800000;
    prim = g_MagicPrimBuffer;
    fade = effect->frame << 9;
    SetFarColor(0, 0, 0);
    *(s32*)&work->head = 0x1C1450;
    *(s32*)&work->tail = 0x6050F0;
    DpqColor(&work->head, fade, &work->fadedHead);
    DpqColor(&work->tail, fade, &work->fadedTail);
    work->fadedHead.cd = 0x52;
    index = effect->kind;
    for (i = 0; i < SPARKS_PER_BURST; i++) {
        work->end.vx = g_MagicSparks[index].pos.vx + g_MagicSparks[index].tail.vx;
        work->end.vy = g_MagicSparks[index].pos.vy + g_MagicSparks[index].tail.vy;
        work->end.vz = g_MagicSparks[index].pos.vz + g_MagicSparks[index].tail.vz;
        work->otz = RotTransPers(&g_MagicSparks[index].pos, (s32*)&prim->x0, &work->p, &work->flag);
        RotTransPers(&work->end, (s32*)&prim->x1, &work->p, &work->flag);
        setlen(prim, 4);
        *(s32*)&prim->r0 = *(s32*)&work->fadedHead;
        *(s32*)&prim->r1 = *(s32*)&work->fadedTail;
        addPrim(&g_cDb->ot[work->otz >> 2], prim);
        if (!g_BattlePaused) {
            g_MagicSparks[index].pos.vx += g_MagicSparks[index].velocity.vx;
            g_MagicSparks[index].pos.vy += g_MagicSparks[index].velocity.vy;
            g_MagicSparks[index].pos.vz += g_MagicSparks[index].velocity.vz;
        }
        if (++index >= SPARK_COUNT) {
            index = 0;
        }
        prim++;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
