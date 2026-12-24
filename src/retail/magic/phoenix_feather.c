//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"
#include "effect_prims.h"

#define SEGMENTS 8
#define SEGMENT_HEIGHT 1000

extern SVECTOR g_MagicFeatherCorners[4];

// In the scratchpad
typedef struct {
    MATRIX matrix;
    s32 pad20[8];
    long otz;
    long p;
    long flag;
} MagicFeatherWork;

#define FEATHER_WORK ((MagicFeatherWork*)0x1F800000)

// A tall strip that opens, then leans over and closes.
void MagicDrawFeather(void) {
    MATRIX* matrix = &FEATHER_WORK->matrix;
    long* otz = &FEATHER_WORK->otz;
    long* p = &FEATHER_WORK->p;
    long* flag = &FEATHER_WORK->flag;
    MagicPhoenixEffect* effect = CURRENT_EFFECT;
    POLY_F4* prim;
    s32 frame;
    s32 width;
    s32 i;

    frame = effect->frame;
    if (frame < 5) {
        width = effect->scale * frame / 5;
    } else if ((frame -= 5) < 30) {
        width = effect->scale;
    } else if ((frame -= 30) < 5) {
        if (!g_BattlePaused) {
            effect->velocity.vx -= effect->spin;
        }
        width = effect->scale;
    } else if ((frame -= 5) < 5) {
        if (!g_BattlePaused) {
            effect->velocity.vx -= effect->spin;
        }
        width = effect->scale + -effect->scale * frame / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicFeatherCorners[0].vx = g_MagicFeatherCorners[2].vx = -width;
    g_MagicFeatherCorners[1].vx = g_MagicFeatherCorners[3].vx = width;
    RotMatrixYXZ(&effect->velocity, matrix);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    CompMatrix(&g_MagicView, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicFeatherCorners[0].vy = g_MagicFeatherCorners[1].vy = -SEGMENT_HEIGHT;
    g_MagicFeatherCorners[2].vy = g_MagicFeatherCorners[3].vy = 0;
    prim = g_MagicPrimBuffer;
    for (i = 0; i < SEGMENTS; i++) {
        *otz = RotAverage4(&g_MagicFeatherCorners[0], &g_MagicFeatherCorners[1], &g_MagicFeatherCorners[2],
            &g_MagicFeatherCorners[3], (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3,
            p, flag);
        if (!(*flag & GTE_CLIP_FLAGS)) {
            prim->tag = PRIM_LENGTH(5);
            PRIM_WORD(prim->r0) = (PRIM_POLY_F4 | PRIM_TRANS) << 24 | 0x408080;
            AddPrim(&g_cDb->ot[*otz >> 2], prim);
            prim++;
        }
        g_MagicFeatherCorners[0].vy -= SEGMENT_HEIGHT;
        g_MagicFeatherCorners[1].vy -= SEGMENT_HEIGHT;
        g_MagicFeatherCorners[2].vy -= SEGMENT_HEIGHT;
        g_MagicFeatherCorners[3].vy -= SEGMENT_HEIGHT;
    }
    g_MagicPrimBuffer = prim;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
