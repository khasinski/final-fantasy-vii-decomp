//! PSYQ=3.3 CC1=2.6.3
// brizag2
#include <psxsdk/inline_c.h>
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define POLY_G4_SEMI_TRANS 0x3A000000

// Of the SDK's inline macros.
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4; sll $13, %1, 4; sll $14, %2, 4; ctc2 $12, $21; ctc2 $13, $22; ctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")

// A ridge of ice that grows along an arc around the target.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 height;
    s16 yaw;
    s16 spin;
    s16 length; // in segments
    s16 growth;
    s16 maxLength;
    s16 bend; // the angle between two segments
    s16 endFrame;
    s16 fadeFrame;
    s16 fadeLength;
    s16 radius;
    s16 halfHeight;
    s16 halfWidth;
    s16 colors;
} MagicPillarEffect;

// The variables of the renderer, in the scratchpad.
typedef struct {
    SVECTOR rotation;
    SVECTOR bend;
    MATRIX view;
    MATRIX turn;
    SVECTOR outer[2]; // the ends of a segment
    SVECTOR inner[2];
    SVECTOR ridge[2];
    CVECTOR colors[4];
    CVECTOR shaded[2];
    s32 pad98[2];
    s32 otz;
    s32 padA4;
    VECTOR turned;
} MagicPillarWork;

extern MagicPillarEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicCenter;
extern s32 g_MagicPillarColors[];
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
    POLY_G4* back;
    MagicPillarEffect* effect = CURRENT_EFFECT;
    s32 level;
    s32 count;
    s32 half;
    s32 i;

    work->rotation.vx = 0;
    work->rotation.vy = effect->yaw;
    work->rotation.vz = 0;
    RotMatrix(&work->rotation, &work->view);
    work->view.t[0] = g_MagicCenter.vx;
    work->view.t[1] = effect->height;
    work->view.t[2] = g_MagicCenter.vz;
    CompMatrix(&g_BattleWorldView.m, &work->view, &work->view);
    work->bend.vx = 0;
    work->bend.vy = effect->bend;
    work->bend.vz = 0;
    RotMatrix(&work->bend, &work->turn);
    work->outer[1].vx = effect->radius;
    work->outer[1].vy = 0;
    work->outer[1].vz = 0;
    work->inner[1].vx = effect->radius - effect->halfWidth - effect->halfWidth;
    work->inner[1].vy = -effect->halfHeight;
    work->inner[1].vz = 0;
    work->ridge[1].vx = effect->radius - effect->halfWidth;
    work->ridge[1].vy = effect->halfHeight;
    work->ridge[1].vz = 0;
    *(s32*)&work->colors[0] = g_MagicPillarColors[effect->colors];
    *(s32*)&work->colors[1] = g_MagicPillarColors[effect->colors + 1];
    *(s32*)&work->colors[2] = g_MagicPillarColors[effect->colors + 2];
    *(s32*)&work->colors[3] = g_MagicPillarColors[effect->colors + 3];
    if (effect->frame >= effect->fadeFrame) {
        level = 0x1000 / effect->fadeLength * (effect->frame - effect->fadeFrame);
        FADE_COLORS(level);
    } else if (effect->frame < 6) {
        level = 0x1000 - effect->frame * 682;
        FADE_COLORS(level);
    }
    work->shaded[0] = work->colors[0];
    work->shaded[1] = work->colors[2];
    count = effect->length;
    half = count / 2;
    gte_SetTransMatrix(&work->view);
    for (i = 0; i < count; i++) {
        back = prim + 1;
        work->outer[0] = work->outer[1];
        gte_SetRotMatrix(&work->turn);
        TURN(&work->outer[0]);
        work->inner[0] = work->inner[1];
        gte_stlvnl(&work->turned);
        TURN(&work->inner[0]);
        SET_TURNED(&work->outer[1]);
        work->ridge[0] = work->ridge[1];
        gte_stlvnl(&work->turned);
        TURN(&work->ridge[0]);
        SET_TURNED(&work->inner[1]);
        gte_stlvnl(&work->turned);
        SET_TURNED(&work->ridge[1]);
        gte_SetRotMatrix(&work->view);
        gte_ldv3(&work->outer[0], &work->outer[1], &work->ridge[1]);
        gte_rtpt();
        level = ((i < half ? i + 1 : count - i) << 12) / half;
        gte_stsxy3(&back->x0, &back->x1, &back->x3);
        gte_ldv3(&work->inner[0], &work->inner[1], &work->ridge[0]);
        gte_rtpt();
        setPolyG4(prim);
        setPolyG4(back);
        *(s32*)&prim->x2 = *(s32*)&back->x0;
        *(s32*)&prim->x3 = *(s32*)&back->x1;
        gte_stsxy3(&prim->x0, &prim->x1, &back->x2);
        gte_avsz3();
        gte_stotz(&work->otz);
        gte_SetFarColor(work->colors[1].r, work->colors[1].g, work->colors[1].b);
        gte_ldrgb(&work->colors[0]);
        gte_lddp(level);
        gte_dpcs();
        *(s32*)&prim->r0 = *(s32*)&work->shaded[0] | POLY_G4_SEMI_TRANS;
        *(s32*)&prim->r2 = *(s32*)&work->shaded[1];
        *(s32*)&back->r0 = *(s32*)&work->shaded[1] | POLY_G4_SEMI_TRANS;
        *(s32*)&back->r2 = *(s32*)&work->shaded[0];
        gte_strgb(&work->shaded[0]);
        gte_SetFarColor(work->colors[3].r, work->colors[3].g, work->colors[3].b);
        gte_ldrgb(&work->colors[2]);
        gte_dpcs();
        *(s32*)&prim->r1 = *(s32*)&work->shaded[0];
        *(s32*)&back->r3 = *(s32*)&work->shaded[0];
        gte_strgb(&work->shaded[1]);
        *(s32*)&prim->r3 = *(s32*)&work->shaded[1];
        *(s32*)&back->r1 = *(s32*)&work->shaded[1];
        addPrim(&g_cDb->ot[work->otz >> 2], prim);
        addPrim(&g_cDb->ot[work->otz >> 2], back);
        g_BattleSennkokuTargetMask += 2;
        g_BattleSennkokuCandidateMask += 2;
        prim += 2;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= effect->endFrame) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->length >= effect->maxLength) {
            effect->yaw += effect->spin;
        }
        effect->length += effect->growth;
        effect->length = effect->length < 2                   ? 2
                         : effect->length > effect->maxLength ? effect->maxLength
                                                              : effect->length;
        effect->frame++;
    }
}
