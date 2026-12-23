//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 speed;
    SVECTOR rotation;
    SVECTOR* edge;
    s16 pad1C[2];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
// The two ends of the sword; scratchpad work area
typedef struct {
    SVECTOR last[2];
    SVECTOR middle[2];
    SVECTOR stretch;
    VECTOR now[2];
    MATRIX matrix;
    long flag;
} MagicSwordWork;

typedef struct {
    SVECTOR vector;
    s32 pad8[4];
    MATRIX matrix;
} MagicRideWork;

typedef struct {
    u8 pad0[0xC];
    s16 flags;
    u8 padE[0x66];
} MagicActorState;

#define ODIN_SWORD_BONE 18
#define EDGES_PER_FRAME 4

#define EDGE_FRAMES 36

extern CVECTOR g_MagicEdgeColor;
extern SVECTOR g_MagicSwordEnds[2];
extern MagicSwordWork* g_MagicSwordWork;
extern SVECTOR g_MagicEdges[][2];
extern MagicActorState g_BattleActorStates[];
extern s32 g_MagicTargets;
extern s16 g_MagicCutLength;
extern s32 g_MagicSwordGlows;
extern s32 g_MagicSwordPulse;
extern ModelRenderDesc g_MagicSword;
extern BattleModel* g_MagicRider;
extern SVECTOR g_MagicRiderPos;
extern SVECTOR g_MagicStageRotation;
extern MATRIX g_MagicStageMatrix;
extern MATRIX g_MagicShadowMatrix;
extern ModelRenderDesc g_MagicShadow;
extern MagicRideWork* g_MagicRideWork; // in the scratchpad

SVECTOR* ApplyMatrixSV(MATRIX* matrix, SVECTOR* in, SVECTOR* out);
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
void MagicGetStretch(SVECTOR* from, SVECTOR* to, s32 length, SVECTOR* out);
void* MagicAddGlowPrims(ModelRenderDesc* desc, u_long** ot, s32 shift, void* prim);
void MagicDrawEdge(void);
void MagicSpawnGlints(s32 count);
void MagicSpawnGhosts(void);

// A strip of the sword's trail, between one edge and the one before. The trail fades towards its end, which catches up
// after the sword has stopped.
void MagicDrawEdge(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    POLY_G4* prim;
    s32 frame = effect->frame;
    s32 total = frame + effect->startFrame;
    s32 fadeFrom;
    s32 fadeTo;
    s32 otz;
    long p;
    long flag;
    u32 color;

    if (total < EDGE_FRAMES && frame < EDGE_FRAMES) {
        fadeFrom = ((frame + 1) << 12) / EDGE_FRAMES;
        fadeTo = (frame << 12) / EDGE_FRAMES;
    } else if (total >= EDGE_FRAMES && (total -= EDGE_FRAMES) < 24) {
        fadeFrom = ((frame - total + 1) << 12) / EDGE_FRAMES;
        fadeTo = ((frame - total) << 12) / EDGE_FRAMES;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    prim = g_BattlePrim;
    otz = RotAverage4(&effect->edge[-2], &effect->edge[-1], &effect->edge[0], &effect->edge[1], (long*)&prim->x0,
                      (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &p, &flag);
    if (!(flag & 0x60000)) {
        prim->tag = 0x08000000;
        DpqColor(&g_MagicEdgeColor, fadeFrom, (CVECTOR*)&color);
        *(u32*)&prim->r0 = *(u32*)&prim->r1 = color | 0x3A000000;
        DpqColor(&g_MagicEdgeColor, fadeTo, (CVECTOR*)&color);
        *(u32*)&prim->r2 = *(u32*)&prim->r3 = color;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_BattlePrim = prim + 1;
    }
    if (!g_BattlePaused) {
        effect->frame += EDGES_PER_FRAME;
    }
}

// Where the sword is, and three steps between that and where it was.
void MagicUpdateSword(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicOdinEffect* child;
    s32 part;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    BattleComputeRelativeMatrix(&g_MagicView, &g_BattleModels[3].boneTransforms[ODIN_SWORD_BONE].m,
                                &g_MagicSwordWork->matrix);
    SetRotMatrix(&g_MagicSwordWork->matrix);
    SetTransMatrix(&g_MagicSwordWork->matrix);
    RotTrans(&g_MagicSwordEnds[0], &g_MagicSwordWork->now[0], &g_MagicSwordWork->flag);
    RotTrans(&g_MagicSwordEnds[1], &g_MagicSwordWork->now[1], &g_MagicSwordWork->flag);
    if (effect->startFrame != 0) {
        g_MagicSwordWork->last[0] = g_MagicEdges[effect->startFrame - 1][0];
        g_MagicSwordWork->last[1] = g_MagicEdges[effect->startFrame - 1][1];
        for (i = 1; i <= EDGES_PER_FRAME; i++) {
            part = (i << 12) / EDGES_PER_FRAME;
            g_MagicSwordWork->middle[0].vx =
                (part * g_MagicSwordWork->now[0].vx + g_MagicSwordWork->last[0].vx * (0x1000 - part)) >> 12;
            g_MagicSwordWork->middle[0].vy =
                (part * g_MagicSwordWork->now[0].vy + g_MagicSwordWork->last[0].vy * (0x1000 - part)) >> 12;
            g_MagicSwordWork->middle[0].vz =
                (part * g_MagicSwordWork->now[0].vz + g_MagicSwordWork->last[0].vz * (0x1000 - part)) >> 12;
            g_MagicSwordWork->middle[1].vx =
                (part * g_MagicSwordWork->now[1].vx + g_MagicSwordWork->last[1].vx * (0x1000 - part)) >> 12;
            g_MagicSwordWork->middle[1].vy =
                (part * g_MagicSwordWork->now[1].vy + g_MagicSwordWork->last[1].vy * (0x1000 - part)) >> 12;
            g_MagicSwordWork->middle[1].vz =
                (part * g_MagicSwordWork->now[1].vz + g_MagicSwordWork->last[1].vz * (0x1000 - part)) >> 12;
            MagicGetStretch(&g_MagicSwordWork->middle[0], &g_MagicSwordWork->middle[1], 1400,
                            &g_MagicSwordWork->stretch);
            g_MagicEdges[effect->startFrame][0].vx = g_MagicSwordWork->middle[0].vx + g_MagicSwordWork->stretch.vx;
            g_MagicEdges[effect->startFrame][0].vy = g_MagicSwordWork->middle[0].vy + g_MagicSwordWork->stretch.vy;
            g_MagicEdges[effect->startFrame][0].vz = g_MagicSwordWork->middle[0].vz + g_MagicSwordWork->stretch.vz;
            g_MagicEdges[effect->startFrame][1].vx = g_MagicSwordWork->middle[1].vx + g_MagicSwordWork->stretch.vx * 2;
            g_MagicEdges[effect->startFrame][1].vy = g_MagicSwordWork->middle[1].vy + g_MagicSwordWork->stretch.vy * 2;
            g_MagicEdges[effect->startFrame][1].vz = g_MagicSwordWork->middle[1].vz + g_MagicSwordWork->stretch.vz * 2;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawEdge)];
            child->startFrame = effect->frame * EDGES_PER_FRAME + i - 1;
            child->frame = EDGES_PER_FRAME - i;
            child->edge = g_MagicEdges[effect->startFrame];
            effect->startFrame++;
        }
    } else {
        g_MagicEdges[effect->startFrame][0].vx = g_MagicSwordWork->now[0].vx;
        g_MagicEdges[effect->startFrame][0].vy = g_MagicSwordWork->now[0].vy;
        g_MagicEdges[effect->startFrame][0].vz = g_MagicSwordWork->now[0].vz;
        g_MagicEdges[effect->startFrame][1].vx = g_MagicSwordWork->now[1].vx;
        g_MagicEdges[effect->startFrame][1].vy = g_MagicSwordWork->now[1].vy;
        g_MagicEdges[effect->startFrame][1].vz = g_MagicSwordWork->now[1].vz;
        effect->startFrame++;
    }
    if (++effect->frame >= 9) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicToggleTargets(void) {
    s32 i;

    for (i = 0; i < 10; i++) {
        if ((g_MagicTargets >> i) & 1) {
            g_BattleActorStates[i].flags ^= 2;
        }
    }
}

// Odin on his horse: falls from the sky, runs and strikes twice, leaves.
void MagicUpdateRide(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    EffectModelStartEvent* event;
    MagicOdinEffect* child;
    s32 frame;
    s32 i;
    s32 unused[2];

    if (g_MagicSwordGlows) {
        frame = g_MagicSwordPulse % 5;
        g_MagicSword.color = ((rsin((frame << 12) / 5) << 10) >> 12) + 0x400;
        SetRotMatrix(&g_BattleModels[3].boneTransforms[ODIN_SWORD_BONE].m);
        SetTransMatrix(&g_BattleModels[3].boneTransforms[ODIN_SWORD_BONE].m);
        SetFarColor(0, 0, 0);
        g_BattlePrim = MagicAddGlowPrims(&g_MagicSword, g_cDb->ot, 12, g_BattlePrim);
    }
    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 84) {
        goto place;
    }
    frame -= 84;
    if (frame < 60) {
        if (frame == 0) {
            event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->Pos.vx = 0;
            event->Pos.vy = -30000;
            event->Pos.vz = 0;
            event->RotY = g_MagicStageRotation.vy + 0x800;
            g_MagicRider->colorR = 0;
            g_MagicRider->colorG = 0;
            g_MagicRider->colorB = 0;
            g_MagicSwordGlows = 1;
            g_MagicRider->blendAlpha = 0x1000;
            g_MagicRider->scale = 0x200;
        }
        goto place;
    }
    frame -= 60;
    if (frame < 25) {
        if (frame == 0) {
            g_MagicRider->scale = 0x1000;
            g_MagicRider->blendAlpha = 0;
            g_MagicRiderPos.vy = -5000;
            g_MagicRiderPos.vz = -4500;
        }
        g_MagicSwordPulse++;
        goto place;
    }
    frame -= 25;
    if (frame < 35) {
        if (frame == 0) {
            effect->speed = -150;
        }
        if (frame < 15) {
            MagicSpawnGlints(3);
        }
        g_MagicRiderPos.vy += effect->speed;
        g_MagicRiderPos.vz += 100;
        g_MagicSwordPulse++;
        effect->speed += 5;
        goto place;
    }
    frame -= 35;
    if (frame < 25) {
        if (frame == 0) {
            g_MagicRiderPos.vy = -300;
            g_MagicRiderPos.vz = -3000;
        }
        if (frame < 19) {
            if (g_MagicRiderPos.vy < 0) {
                g_MagicRiderPos.vy += 15;
                g_MagicRiderPos.vz += 300;
            }
            g_MagicSwordPulse++;
        }
        if (frame == 10) {
            BattleEffectRegister(MagicSpawnGhosts);
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSword)];
            child->startFrame = 0;
        }
        goto place;
    }
    frame -= 25;
    if (frame < 15) {
        goto strike;
    }
    frame -= 15;
    if (frame < 15) {
strike:
        if (frame == 0) {
            g_MagicRiderPos.vy = -150;
            g_MagicRiderPos.vz = 0;
        }
        if (frame < 9) {
            if (g_MagicRiderPos.vy < 0) {
                g_MagicRiderPos.vy += 15;
                g_MagicRiderPos.vz += 300;
            }
            g_MagicSwordPulse++;
        }
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnGhosts);
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSword)];
            child->startFrame = 0;
        }
        goto place;
    }
    frame -= 15;
    if (frame < g_MagicCutLength) {
        if (frame == 0) {
            g_MagicRider->specialFlags |= 2;
            g_MagicSwordGlows = 0;
        }
        goto next;
    }
    frame -= g_MagicCutLength;
    if (frame < 15) {
        if (frame == 0) {
            g_MagicRider->specialFlags &= ~3;
            g_MagicSwordGlows = 1;
            g_MagicRiderPos.vy = -1600;
            g_MagicRiderPos.vz = 0;
        }
        if (frame < 8) {
            g_MagicRiderPos.vy += 200;
        } else if (frame == 8) {
            effect->speed = -500;
            g_MagicRider->colorR = g_MagicRider->colorG = g_MagicRider->colorB = 0;
            g_MagicRider->blendAlpha = 0;
            for (i = 0; i < g_MagicRider->numBones; i++) {
                g_MagicRider->boneFlags[i] = 8;
            }
        } else {
            g_MagicRider->blendAlpha = ((frame - 8) << 12) / 7;
            g_MagicRiderPos.vy += effect->speed;
            effect->speed += 50;
        }
        g_MagicRiderPos.vz += 500;
        if (frame != 0) {
            g_MagicShadowMatrix.t[0] = g_MagicRiderPos.vx;
            g_MagicShadowMatrix.t[1] = 0;
            g_MagicShadowMatrix.t[2] = g_MagicRiderPos.vz - 1000;
            CompMatrix(&g_MagicView, &g_MagicShadowMatrix, &g_MagicRideWork->matrix);
            SetRotMatrix(&g_MagicRideWork->matrix);
            SetTransMatrix(&g_MagicRideWork->matrix);
            g_BattlePrim = BattleModelAddPrims(&g_MagicShadow, g_cDb->otShadow, 0, g_BattlePrim);
        }
        if (frame == 14) {
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
        }
        g_MagicSwordPulse++;
        goto place;
    }
    effect->startFrame = EFFECT_DONE;
place:
    ApplyMatrixSV(&g_MagicStageMatrix, &g_MagicRiderPos, &g_MagicRideWork->vector);
    g_MagicRider->rootTrans.vx = g_MagicStageMatrix.t[0] + g_MagicRideWork->vector.vx;
    g_MagicRider->rootTrans.vy = g_MagicStageMatrix.t[1] + g_MagicRideWork->vector.vy;
    g_MagicRider->rootTrans.vz = g_MagicStageMatrix.t[2] + g_MagicRideWork->vector.vz;
next:
    effect->frame++;
}
