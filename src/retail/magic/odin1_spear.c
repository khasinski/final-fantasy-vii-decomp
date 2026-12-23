//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
typedef struct {
    SVECTOR vector;
    VECTOR scale;
    MATRIX matrix;
    s32 depth;
    long p;
    long flag;
} MagicSpearWork;

#define ODIN_SPEAR_BONE 8

extern ModelRenderDesc g_MagicSpear;
extern ModelRenderDesc g_MagicSpearShine;
extern MATRIX g_MagicSpearMatrix;
extern MATRIX g_MagicSpearOffset;
extern SVECTOR g_MagicSpearEnds[2];
extern SVECTOR g_MagicSpearTrail[2][2]; // where the ends were, by frame
extern s32 g_MagicSpearTrailStep;
extern s32 g_MagicSpearHasTrail;
extern MagicSpearWork* g_MagicSpearWork; // in the scratchpad

void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
s32 MagicEaseCamera(s32 progress, s32 strength);
void MagicUpdateZoom(void);

void MagicStartZoom(s32 from, s32 to, s32 frames) {
    MagicOdinEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateZoom)];

    effect->pos.vx = from;
    effect->pos.vy = to;
    effect->pos.vz = frames;
}

// In the hand, thrown up out of sight, coming down large and small again, and in the target.
void MagicDrawSpear(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    MATRIX* hand = &g_BattleModels[3].boneTransforms[ODIN_SPEAR_BONE].m;
    MATRIX* matrix;
    POLY_G4* poly;
    s32 progress;

    if (frame < 162) {
        matrix = hand;
        goto draw;
    }
    frame -= 162;
    if (frame < 18) {
        if (frame == 0) {
            BattleComputeRelativeMatrix(&g_MagicView, hand, &g_MagicSpearMatrix);
            effect->pos.vx = g_MagicSpearMatrix.t[0];
            effect->pos.vy = g_MagicSpearMatrix.t[1];
            effect->pos.vz = g_MagicSpearMatrix.t[2];
            g_MagicSpearWork->vector.vx = 1995;
            g_MagicSpearWork->vector.vy = 0;
            g_MagicSpearWork->vector.vz = 0;
            RotMatrixYXZ(&g_MagicSpearWork->vector, &g_MagicSpearMatrix);
            effect->rotation.vx = 0;
            effect->rotation.vy = (rcos(1995) * 30000) >> 12;
            effect->rotation.vz = (rsin(1995) * 30000) >> 12;
        }
        if (!g_BattlePaused) {
            progress = MagicEaseCamera((frame << 12) / 18, -0x380);
            g_MagicSpearMatrix.t[0] = effect->pos.vx + ((effect->rotation.vx * progress) >> 12);
            g_MagicSpearMatrix.t[1] = effect->pos.vy + ((effect->rotation.vy * progress) >> 12);
            g_MagicSpearMatrix.t[2] = effect->pos.vz + ((effect->rotation.vz * progress) >> 12);
        }
        CompMatrix(&g_MagicView, &g_MagicSpearMatrix, &g_MagicSpearWork->matrix);
        g_MagicSpearWork->scale.vx = g_MagicSpearWork->scale.vy = g_MagicSpearWork->scale.vz =
            ((MagicEaseCamera((frame << 12) / 18, -0x280) * 0x2000) >> 12) + 0x1000;
        ScaleMatrix(&g_MagicSpearWork->matrix, &g_MagicSpearWork->scale);
        g_MagicSpearHasTrail = 0;
        matrix = &g_MagicSpearWork->matrix;
        goto draw;
    }
    frame -= 18;
    if (frame < 35) {
        if (frame == 0) {
            g_MagicSpearWork->vector.vx = 0x540;
            g_MagicSpearWork->vector.vy = 0;
            g_MagicSpearWork->vector.vz = 0;
            RotMatrixYXZ(&g_MagicSpearWork->vector, &g_MagicSpearMatrix);
            effect->rotation.vx = 0;
            effect->rotation.vy = (rcos(0x540) * 7000) >> 12;
            effect->rotation.vz = (rsin(0x540) * 7000) >> 12;
            effect->pos.vx = 0;
            effect->pos.vy = -20000 - effect->rotation.vy;
            effect->pos.vz = -effect->rotation.vz;
            effect->rotation.vx = 0;
            effect->rotation.vy = effect->rotation.vy * 35 / 20;
            effect->rotation.vz = effect->rotation.vz * 35 / 20;
            g_MagicSpearHasTrail = 0;
        }
        if (!g_BattlePaused) {
            progress = MagicEaseCamera((frame << 12) / 35, 0x1FF);
            g_MagicSpearMatrix.t[0] = effect->pos.vx + ((effect->rotation.vx * progress) >> 12);
            g_MagicSpearMatrix.t[1] = effect->pos.vy + ((effect->rotation.vy * progress) >> 12);
            g_MagicSpearMatrix.t[2] = effect->pos.vz + ((effect->rotation.vz * progress) >> 12);
        }
        CompMatrix(&g_MagicView, &g_MagicSpearMatrix, &g_MagicSpearWork->matrix);
        progress = MagicEaseCamera((frame << 12) / 35, 0x4FF);
        g_MagicSpearWork->scale.vx = g_MagicSpearWork->scale.vy = g_MagicSpearWork->scale.vz =
            ((progress * -0xEE00) >> 12) + 0xF000;
        ScaleMatrix(&g_MagicSpearWork->matrix, &g_MagicSpearWork->scale);
        g_MagicSpearOffset.t[1] = 0xA79 - ((g_MagicSpearWork->scale.vy * 0xA79) >> 12);
        CompMatrix(&g_MagicSpearWork->matrix, &g_MagicSpearOffset, &g_MagicSpearWork->matrix);
        matrix = &g_MagicSpearWork->matrix;
        goto draw;
    }
    frame -= 35;
    if (frame < 45) {
        if (!g_BattlePaused) {
            effect->frame++;
        }
        return;
    }
    frame -= 45;
    if (frame < 35) {
        if (frame == 0) {
            g_MagicSpearMatrix.t[0] = 0;
            g_MagicSpearMatrix.t[1] = -17700;
            g_MagicSpearMatrix.t[2] = 3400;
            g_MagicSpearWork->vector.vx = 0;
            g_MagicSpearWork->vector.vy = 0;
            g_MagicSpearWork->vector.vz = 0;
            RotMatrixYXZ(&g_MagicSpearWork->vector, &g_MagicSpearMatrix);
            g_MagicSpearHasTrail = 0;
        }
        if (frame < 5 && !g_BattlePaused) {
            g_MagicSpearMatrix.t[1] += 3000;
        }
        CompMatrix(&g_MagicView, &g_MagicSpearMatrix, &g_MagicSpearWork->matrix);
        matrix = &g_MagicSpearWork->matrix;
        goto draw;
    }
    effect->startFrame = EFFECT_DONE;
    return;

draw:
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSpear, g_cDb->ot, 12, g_BattlePrim);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSpearShine, &g_cDb->ot[-16], 12, g_BattlePrim);
    BattleComputeRelativeMatrix(&g_MagicView, matrix, &g_MagicSpearWork->matrix);
    SetRotMatrix(&g_MagicSpearWork->matrix);
    SetTransMatrix(&g_MagicSpearWork->matrix);
    RotTrans(&g_MagicSpearEnds[0], &g_MagicSpearWork->scale, &g_MagicSpearWork->flag);
    g_MagicSpearTrail[g_MagicSpearTrailStep][0].vx = g_MagicSpearWork->scale.vx;
    g_MagicSpearTrail[g_MagicSpearTrailStep][0].vy = g_MagicSpearWork->scale.vy;
    g_MagicSpearTrail[g_MagicSpearTrailStep][0].vz = g_MagicSpearWork->scale.vz;
    RotTrans(&g_MagicSpearEnds[1], &g_MagicSpearWork->scale, &g_MagicSpearWork->flag);
    g_MagicSpearTrail[g_MagicSpearTrailStep][1].vx = g_MagicSpearWork->scale.vx;
    g_MagicSpearTrail[g_MagicSpearTrailStep][1].vy = g_MagicSpearWork->scale.vy;
    g_MagicSpearTrail[g_MagicSpearTrailStep][1].vz = g_MagicSpearWork->scale.vz;
    g_MagicSpearTrailStep ^= 1;
    if (g_MagicSpearHasTrail) {
        SetRotMatrix(&g_MagicView);
        SetTransMatrix(&g_MagicView);
        poly = g_BattlePrim;
        g_MagicSpearWork->depth = RotAverage4(
            &g_MagicSpearTrail[g_MagicSpearTrailStep][0], &g_MagicSpearTrail[g_MagicSpearTrailStep][1],
            &g_MagicSpearTrail[g_MagicSpearTrailStep ^ 1][0], &g_MagicSpearTrail[g_MagicSpearTrailStep ^ 1][1],
            (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &g_MagicSpearWork->p,
            &g_MagicSpearWork->flag);
        if (!(g_MagicSpearWork->flag & 0x60000)) {
            poly->tag = 0x08000000;
            *(u32*)&poly->r0 = *(u32*)&poly->r1 = 0x3A000000;
            *(u32*)&poly->r2 = *(u32*)&poly->r3 = 0x3A400080;
            AddPrim(&g_cDb->ot[g_MagicSpearWork->depth >> 2], poly);
            g_BattlePrim = poly + 1;
        }
    }
    g_MagicSpearHasTrail = 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
