//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define TRAIL_STEPS 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR ends[2];
    KnightTrailDesc* desc;
    KnightModel* knight;
    s16 duration;
    s16 pad1E;
} KnightTrailEffect;

typedef struct {
    s32 otz;
    s32 depth;
    s32 flag;
    SVECTOR ends[2];
    SVECTOR edge[2];
    SVECTOR pivot;
    SVECTOR lastEdge[2];
    VECTOR dir;
    VECTOR pad54;
    MATRIX m;
    CVECTOR color;
} KnightTrailWork;

extern KnightTrailEffect g_BattleEffectSlots[];
extern KnightTrailWork* g_MagicTrailWork;
extern MATRIX g_MagicIdentity;

void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);

static inline s32 MagicLerp(s32 from, s32 to, s32 t) { return from + (((to - from) * t) >> 12); }

// The band that a sword leaves behind since the last frame, in steps on an arc around the hand.
void MagicDrawSwordTrail(void) {
    KnightTrailEffect* effect = CURRENT_EFFECT;
    KnightTrailDesc* desc = effect->desc;
    KnightModel* knight = effect->knight;
    POLY_G4* poly;
    s32 near;
    s32 far;
    s32 nearPart;
    s32 farPart;
    s32 lastT;
    s32 t;
    s32 i;

    if (knight->flags & KNIGHT_IN_VIEW) {
        SetRotMatrix(&knight->bones[knight->swordBone].m);
        SetTransMatrix(&knight->bones[knight->swordBone].m);
    } else {
        BattleComputeRelativeMatrix(&g_MagicView, &knight->bones[knight->swordBone].m, &g_MagicTrailWork->m);
        SetRotMatrix(&g_MagicTrailWork->m);
        SetTransMatrix(&g_MagicTrailWork->m);
    }
    RotTrans(&desc->ends[0], &g_MagicTrailWork->dir, &g_MagicTrailWork->flag);
    g_MagicTrailWork->ends[0].vx = g_MagicTrailWork->dir.vx;
    g_MagicTrailWork->ends[0].vy = g_MagicTrailWork->dir.vy;
    g_MagicTrailWork->ends[0].vz = g_MagicTrailWork->dir.vz;
    RotTrans(&desc->ends[1], &g_MagicTrailWork->dir, &g_MagicTrailWork->flag);
    g_MagicTrailWork->ends[1].vx = g_MagicTrailWork->dir.vx;
    g_MagicTrailWork->ends[1].vy = g_MagicTrailWork->dir.vy;
    g_MagicTrailWork->ends[1].vz = g_MagicTrailWork->dir.vz;

    near = (abs(desc->ends[0].vz) * knight->scale) >> 12;
    far = (abs(desc->ends[1].vz) * knight->scale) >> 12;
    if (near + far != 0) {
        nearPart = abs((near << 12) / (near + far));
        farPart = abs((far << 12) / (near + far));
    } else {
        nearPart = farPart = 0;
    }

    g_MagicTrailWork->lastEdge[0] = effect->ends[0];
    g_MagicTrailWork->lastEdge[1] = effect->ends[1];
    SetFarColor(0, 0, 0);
    lastT = 0;
    if (effect->frame >= 2) {
        if (knight->flags & KNIGHT_IN_VIEW) {
            SetRotMatrix(&g_MagicIdentity);
            SetTransMatrix(&g_MagicIdentity);
        } else {
            SetRotMatrix(&g_MagicView);
            SetTransMatrix(&g_MagicView);
        }
        poly = g_BattlePrim;
        for (i = 1; i <= TRAIL_STEPS; i++) {
            t = (i << 12) / TRAIL_STEPS;
            g_MagicTrailWork->edge[0].vx =
                effect->ends[0].vx + (((g_MagicTrailWork->ends[0].vx - effect->ends[0].vx) * t) >> 12);
            g_MagicTrailWork->edge[0].vy =
                effect->ends[0].vy + (((g_MagicTrailWork->ends[0].vy - effect->ends[0].vy) * t) >> 12);
            g_MagicTrailWork->edge[0].vz =
                effect->ends[0].vz + (((g_MagicTrailWork->ends[0].vz - effect->ends[0].vz) * t) >> 12);
            g_MagicTrailWork->edge[1].vx =
                effect->ends[1].vx + (((g_MagicTrailWork->ends[1].vx - effect->ends[1].vx) * t) >> 12);
            g_MagicTrailWork->edge[1].vy =
                effect->ends[1].vy + (((g_MagicTrailWork->ends[1].vy - effect->ends[1].vy) * t) >> 12);
            g_MagicTrailWork->edge[1].vz =
                effect->ends[1].vz + (((g_MagicTrailWork->ends[1].vz - effect->ends[1].vz) * t) >> 12);
            g_MagicTrailWork->pivot.vx =
                (g_MagicTrailWork->edge[0].vx * farPart + g_MagicTrailWork->edge[1].vx * nearPart) >> 12;
            g_MagicTrailWork->pivot.vy =
                (g_MagicTrailWork->edge[0].vy * farPart + g_MagicTrailWork->edge[1].vy * nearPart) >> 12;
            g_MagicTrailWork->pivot.vz =
                (g_MagicTrailWork->edge[0].vz * farPart + g_MagicTrailWork->edge[1].vz * nearPart) >> 12;

            g_MagicTrailWork->dir.vx = g_MagicTrailWork->edge[0].vx - g_MagicTrailWork->pivot.vx;
            g_MagicTrailWork->dir.vy = g_MagicTrailWork->edge[0].vy - g_MagicTrailWork->pivot.vy;
            g_MagicTrailWork->dir.vz = g_MagicTrailWork->edge[0].vz - g_MagicTrailWork->pivot.vz;
            VectorNormal(&g_MagicTrailWork->dir, &g_MagicTrailWork->dir);
            g_MagicTrailWork->edge[0].vx = g_MagicTrailWork->pivot.vx + ((near * g_MagicTrailWork->dir.vx) >> 12);
            g_MagicTrailWork->edge[0].vy = g_MagicTrailWork->pivot.vy + ((near * g_MagicTrailWork->dir.vy) >> 12);
            g_MagicTrailWork->edge[0].vz = g_MagicTrailWork->pivot.vz + ((near * g_MagicTrailWork->dir.vz) >> 12);

            g_MagicTrailWork->dir.vx = g_MagicTrailWork->edge[1].vx - g_MagicTrailWork->pivot.vx;
            g_MagicTrailWork->dir.vy = g_MagicTrailWork->edge[1].vy - g_MagicTrailWork->pivot.vy;
            g_MagicTrailWork->dir.vz = g_MagicTrailWork->edge[1].vz - g_MagicTrailWork->pivot.vz;
            VectorNormal(&g_MagicTrailWork->dir, &g_MagicTrailWork->dir);
            g_MagicTrailWork->edge[1].vx = g_MagicTrailWork->pivot.vx + ((far * g_MagicTrailWork->dir.vx) >> 12);
            g_MagicTrailWork->edge[1].vy = g_MagicTrailWork->pivot.vy + ((far * g_MagicTrailWork->dir.vy) >> 12);
            g_MagicTrailWork->edge[1].vz = g_MagicTrailWork->pivot.vz + ((far * g_MagicTrailWork->dir.vz) >> 12);

            g_MagicTrailWork->otz = RotAverage4(
                &g_MagicTrailWork->lastEdge[0], &g_MagicTrailWork->lastEdge[1], &g_MagicTrailWork->edge[0],
                &g_MagicTrailWork->edge[1], (s32*)&poly->x0, (s32*)&poly->x1, (s32*)&poly->x2, (s32*)&poly->x3,
                &g_MagicTrailWork->depth, &g_MagicTrailWork->flag);
            if (!(g_MagicTrailWork->flag & CLIP_FLAGS)) {
                poly->tag = 0x08000000;
                DpqColor(&desc->color, 0x1000 - lastT, &g_MagicTrailWork->color);
                *(u32*)&poly->r0 = *(u32*)&poly->r1 = (*(u32*)&g_MagicTrailWork->color & 0xFFFFFF) | 0x3A000000;
                DpqColor(&desc->color, 0x1000 - t, &g_MagicTrailWork->color);
                *(u32*)&poly->r2 = *(u32*)&poly->r3 = *(u32*)&g_MagicTrailWork->color;
                AddPrim(&g_cDb->ot[g_MagicTrailWork->otz >> 2], poly);
                poly++;
            }
            lastT = t;
            g_MagicTrailWork->lastEdge[0] = g_MagicTrailWork->edge[0];
            g_MagicTrailWork->lastEdge[1] = g_MagicTrailWork->edge[1];
        }
        g_BattlePrim = poly;
    }

    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= effect->duration - 1) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->ends[0] = g_MagicTrailWork->ends[0];
        effect->ends[1] = g_MagicTrailWork->ends[1];
    }
}

void MagicSpawnSwordTrail(KnightModel* knight, s32 duration, KnightTrailDesc* desc) {
    KnightTrailEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSwordTrail)];

    effect->knight = knight;
    effect->duration = duration;
    effect->desc = desc;
}
