//! PSYQ=3.3 CC1=2.6.3
// brizag2
#include <psxsdk/inline_c.h>
#include "brizag2.h"
#include "brizag_pillar.h"
#include "effect_prims.h"
#include "gte_far_color.h"

// The variables of the renderer, in the scratchpad.
typedef struct {
    SVECTOR rotation;
    SVECTOR bend;
    MATRIX view;
    MATRIX turn;
    SVECTOR middle[2]; // the ends of a segment
    SVECTOR top[2];
    SVECTOR bottom[2];
    CVECTOR colors[4];
    CVECTOR shaded[2];
    s32 pad98[2];
    s32 otz;
    s32 padA4;
    VECTOR turned;
} MagicPillarWork;

extern MagicPillarEffect g_BattleEffectSlots[];
extern u16 g_BattleSennkokuTargetMask;
extern u16 g_BattleSennkokuCandidateMask;

#define FADE_COLORS(level)                                                                                             \
    SetFarColor(0, 0, 0);                                                                                              \
    DpqColor3(&work->colors[0], &work->colors[1], &work->colors[2], level, &work->colors[0], &work->colors[1],         \
              &work->colors[2]);                                                                                       \
    DpqColor(&work->colors[3], level, &work->colors[3])

#define TURN(point)                                                                                                    \
    gte_ldv0(point);                                                                                                   \
    gte_rtv0()

#define SET_TURNED(point)                                                                                              \
    (point)->vx = work->turned.vx;                                                                                     \
    (point)->vy = work->turned.vy;                                                                                     \
    (point)->vz = work->turned.vz

// The far end of a segment is the near end of the next one, whose far end is one turn further.
void MagicDrawPillar(void) {
    MagicPillarWork* work = (MagicPillarWork*)0x1F800000;
    POLY_G4* prim = g_MagicPrimBuffer;
    POLY_G4* lower;
    MagicPillarEffect* effect = CURRENT_EFFECT;
    s32 level;
    s32 count;
    s32 half;
    s32 i;

    work->rotation.vx = 0;
    work->rotation.vy = effect->angle;
    work->rotation.vz = 0;
    RotMatrix(&work->rotation, &work->view);
    work->view.t[0] = g_MagicCenter.vx;
    work->view.t[1] = effect->height;
    work->view.t[2] = g_MagicCenter.vz;
    CompMatrix(&g_BattleWorldView.m, &work->view, &work->view);
    work->bend.vx = 0;
    work->bend.vy = effect->segmentAngle;
    work->bend.vz = 0;
    RotMatrix(&work->bend, &work->turn);
    work->middle[1].vx = effect->radius;
    work->middle[1].vy = 0;
    work->middle[1].vz = 0;
    work->top[1].vx = effect->radius - effect->taper - effect->taper;
    work->top[1].vy = -effect->halfHeight;
    work->top[1].vz = 0;
    work->bottom[1].vx = effect->radius - effect->taper;
    work->bottom[1].vy = effect->halfHeight;
    work->bottom[1].vz = 0;
    *(s32*)&work->colors[0] = g_MagicPillarColors[effect->palette];
    *(s32*)&work->colors[1] = g_MagicPillarColors[effect->palette + 1];
    *(s32*)&work->colors[2] = g_MagicPillarColors[effect->palette + 2];
    *(s32*)&work->colors[3] = g_MagicPillarColors[effect->palette + 3];
    if (effect->frame >= effect->fadeStart) {
        level = 0x1000 / effect->fadeFrames * (effect->frame - effect->fadeStart);
        FADE_COLORS(level);
    } else if (effect->frame < 6) {
        level = 0x1000 - effect->frame * 682;
        FADE_COLORS(level);
    }
    work->shaded[0] = work->colors[0];
    work->shaded[1] = work->colors[2];
    count = effect->segments;
    half = count / 2;
    gte_SetTransMatrix(&work->view);
    for (i = 0; i < count; i++) {
        lower = prim + 1;
        work->middle[0] = work->middle[1];
        gte_SetRotMatrix(&work->turn);
        TURN(&work->middle[0]);
        work->top[0] = work->top[1];
        gte_stlvnl(&work->turned);
        TURN(&work->top[0]);
        SET_TURNED(&work->middle[1]);
        work->bottom[0] = work->bottom[1];
        gte_stlvnl(&work->turned);
        TURN(&work->bottom[0]);
        SET_TURNED(&work->top[1]);
        gte_stlvnl(&work->turned);
        SET_TURNED(&work->bottom[1]);
        gte_SetRotMatrix(&work->view);
        gte_ldv3(&work->middle[0], &work->middle[1], &work->bottom[1]);
        gte_rtpt();
        level = ((i < half ? i + 1 : count - i) << 12) / half;
        gte_stsxy3(&lower->x0, &lower->x1, &lower->x3);
        gte_ldv3(&work->top[0], &work->top[1], &work->bottom[0]);
        gte_rtpt();
        setPolyG4(prim);
        setPolyG4(lower);
        *(s32*)&prim->x2 = *(s32*)&lower->x0;
        *(s32*)&prim->x3 = *(s32*)&lower->x1;
        gte_stsxy3(&prim->x0, &prim->x1, &lower->x2);
        gte_avsz3();
        gte_stotz(&work->otz);
        gte_SetFarColor(work->colors[1].r, work->colors[1].g, work->colors[1].b);
        gte_ldrgb(&work->colors[0]);
        gte_lddp(level);
        gte_dpcs();
        *(s32*)&prim->r0 = *(s32*)&work->shaded[0] | (PRIM_POLY_G4 | PRIM_TRANS) << 24;
        *(s32*)&prim->r2 = *(s32*)&work->shaded[1];
        *(s32*)&lower->r0 = *(s32*)&work->shaded[1] | (PRIM_POLY_G4 | PRIM_TRANS) << 24;
        *(s32*)&lower->r2 = *(s32*)&work->shaded[0];
        gte_strgb(&work->shaded[0]);
        gte_SetFarColor(work->colors[3].r, work->colors[3].g, work->colors[3].b);
        gte_ldrgb(&work->colors[2]);
        gte_dpcs();
        *(s32*)&prim->r1 = *(s32*)&work->shaded[0];
        *(s32*)&lower->r3 = *(s32*)&work->shaded[0];
        gte_strgb(&work->shaded[1]);
        *(s32*)&prim->r3 = *(s32*)&work->shaded[1];
        *(s32*)&lower->r1 = *(s32*)&work->shaded[1];
        addPrim(&g_cDb->ot[work->otz >> 2], prim);
        addPrim(&g_cDb->ot[work->otz >> 2], lower);
        g_BattleSennkokuTargetMask += 2;
        g_BattleSennkokuCandidateMask += 2;
        prim += 2;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->segments >= effect->maxSegments) {
            effect->angle += effect->turn;
        }
        effect->segments += effect->growth;
        effect->segments = effect->segments < 2                     ? 2
                           : effect->segments > effect->maxSegments ? effect->maxSegments
                                                                    : effect->segments;
        effect->frame++;
    }
}
