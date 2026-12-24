//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "climb.h"
#include "effect_prims.h"

#define TRAIL_LIFE 40
#define SWING_FRAMES 15
#define EDGES_PER_FRAME 4
#define BLADE_LENGTH 1000 // every edge of the trail is made this long
#define SCREEN_FLASH_FRAME 36 // the whole screen turns white
#define FLASH_FRAME 37
#define TRAIL_FRAME 56
#define SWING_SOUND_FRAME 59
#define HIT_FRAME 79

extern CVECTOR g_MagicTrailColor;

// The way from b to the point at the given distance from a, on the line through both.
void MagicExtendLine(SVECTOR* a, SVECTOR* b, s32 distance, SVECTOR* out) {
    VECTOR direction;

    direction.vx = b->vx - a->vx;
    direction.vy = b->vy - a->vy;
    direction.vz = b->vz - a->vz;
    VectorNormal(&direction, &direction);
    out->vx = a->vx + (distance * direction.vx >> 12) - b->vx;
    out->vy = a->vy + (distance * direction.vy >> 12) - b->vy;
    out->vz = a->vz + (distance * direction.vz >> 12) - b->vz;
}

// The strip between one edge and the one before, darker where it is older.
void MagicDrawTrail(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    s32 olderLevel = ((effect->frame + 1) << 12) / TRAIL_LIFE;
    s32 newerLevel = (effect->frame << 12) / TRAIL_LIFE;
    POLY_G4* prim;
    s32 otz;
    s32 p;
    s32 flag;
    s32 color;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    otz = RotAverage4(&effect->edges[-1].hilt, &effect->edges[-1].tip, &effect->edges->hilt, &effect->edges->tip,
                      (s32*)&prim->x0, (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x3, &p, &flag);
    if (!(flag & GTE_CLIP_FLAGS)) {
        *(u32*)&prim->tag = PRIM_LENGTH(8);
        DpqColor(&g_MagicTrailColor, olderLevel, (CVECTOR*)&color);
        *(s32*)&prim->r0 = *(s32*)&prim->r1 = color | (PRIM_POLY_G4 | PRIM_TRANS) << 24;
        DpqColor(&g_MagicTrailColor, newerLevel, (CVECTOR*)&color);
        *(s32*)&prim->r2 = *(s32*)&prim->r3 = color;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_MagicPrimBuffer = prim + 1;
    }
    if (!g_BattlePaused) {
        effect->frame += 4;
        if (effect->frame >= TRAIL_LIFE) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Scratchpad work area
typedef struct {
    MagicBladeEdge last;
    MagicBladeEdge edge;
    SVECTOR extra;
    VECTOR hilt;
    VECTOR tip;
    MATRIX matrix;
    s32 flag;
} MagicTrailWork;

extern SVECTOR g_MagicBladeEnds[2];
extern MagicTrailWork* g_MagicTrailWork;
extern MagicBladeEdge g_MagicTrail[];

// Adds four edges a frame between the last place of the blade and the present one.
void MagicUpdateTrail(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    MagicClimbEffect* child;
    s32 t;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                &g_MagicTrailWork->matrix);
    SetRotMatrix(&g_MagicTrailWork->matrix);
    SetTransMatrix(&g_MagicTrailWork->matrix);
    RotTrans(&g_MagicBladeEnds[0], &g_MagicTrailWork->hilt, &g_MagicTrailWork->flag);
    RotTrans(&g_MagicBladeEnds[1], &g_MagicTrailWork->tip, &g_MagicTrailWork->flag);
    if (effect->startFrame != 0) {
        g_MagicTrailWork->last.hilt = g_MagicTrail[effect->startFrame - 1].hilt;
        g_MagicTrailWork->last.tip = g_MagicTrail[effect->startFrame - 1].tip;
        for (i = 1; i <= EDGES_PER_FRAME; i++) {
            t = (i << 12) / EDGES_PER_FRAME;
            g_MagicTrailWork->edge.hilt.vx =
                (t * g_MagicTrailWork->hilt.vx + g_MagicTrailWork->last.hilt.vx * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.hilt.vy =
                (t * g_MagicTrailWork->hilt.vy + g_MagicTrailWork->last.hilt.vy * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.hilt.vz =
                (t * g_MagicTrailWork->hilt.vz + g_MagicTrailWork->last.hilt.vz * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.tip.vx =
                (t * g_MagicTrailWork->tip.vx + g_MagicTrailWork->last.tip.vx * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.tip.vy =
                (t * g_MagicTrailWork->tip.vy + g_MagicTrailWork->last.tip.vy * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.tip.vz =
                (t * g_MagicTrailWork->tip.vz + g_MagicTrailWork->last.tip.vz * (0x1000 - t)) >> 12;
            MagicExtendLine(&g_MagicTrailWork->edge.hilt, &g_MagicTrailWork->edge.tip, BLADE_LENGTH,
                            &g_MagicTrailWork->extra);
            g_MagicTrail[effect->startFrame].hilt.vx = g_MagicTrailWork->edge.hilt.vx + g_MagicTrailWork->extra.vx;
            g_MagicTrail[effect->startFrame].hilt.vy = g_MagicTrailWork->edge.hilt.vy + g_MagicTrailWork->extra.vy;
            g_MagicTrail[effect->startFrame].hilt.vz = g_MagicTrailWork->edge.hilt.vz + g_MagicTrailWork->extra.vz;
            g_MagicTrail[effect->startFrame].tip.vx = g_MagicTrailWork->edge.tip.vx + g_MagicTrailWork->extra.vx * 2;
            g_MagicTrail[effect->startFrame].tip.vy = g_MagicTrailWork->edge.tip.vy + g_MagicTrailWork->extra.vy * 2;
            g_MagicTrail[effect->startFrame].tip.vz = g_MagicTrailWork->edge.tip.vz + g_MagicTrailWork->extra.vz * 2;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTrail)];
            child->startFrame = effect->frame * EDGES_PER_FRAME + i - 1;
            child->frame = EDGES_PER_FRAME - i;
            child->edges = &g_MagicTrail[effect->startFrame];
            effect->startFrame++;
        }
    } else {
        g_MagicTrail[effect->startFrame].hilt.vx = g_MagicTrailWork->hilt.vx;
        g_MagicTrail[effect->startFrame].hilt.vy = g_MagicTrailWork->hilt.vy;
        g_MagicTrail[effect->startFrame].hilt.vz = g_MagicTrailWork->hilt.vz;
        g_MagicTrail[effect->startFrame].tip.vx = g_MagicTrailWork->tip.vx;
        g_MagicTrail[effect->startFrame].tip.vy = g_MagicTrailWork->tip.vy;
        g_MagicTrail[effect->startFrame].tip.vz = g_MagicTrailWork->tip.vz;
        effect->startFrame++;
    }
    if (++effect->frame >= SWING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicFlashWork;

extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;
extern MagicFlashWork* g_MagicFlashWork;

// A gleam on the blade before the swing.
void MagicDrawFlash(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, effect->depthBias);
    g_MagicFlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The blade gleams, leaves a trail while it swings, and all targets are hit after it.
void MagicUpdateAttack(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    MagicClimbEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == SCREEN_FLASH_FRAME) {
        BattleFixedPointRampInit(1);
    }
    if (effect->frame == FLASH_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                    &g_MagicFlashWork->matrix);
        g_MagicFlashWork->pos.vx = 0;
        g_MagicFlashWork->pos.vy = 0;
        g_MagicFlashWork->pos.vz = -500;
        ApplyMatrixSV(&g_MagicFlashWork->matrix, &g_MagicFlashWork->pos, &g_MagicFlashWork->pos);
        child->pos.vx = g_MagicFlashWork->pos.vx + g_MagicFlashWork->matrix.t[0];
        child->pos.vy = g_MagicFlashWork->pos.vy + g_MagicFlashWork->matrix.t[1];
        child->pos.vz = g_MagicFlashWork->pos.vz + g_MagicFlashWork->matrix.t[2];
        child->depthBias = -1000;
        BattleFixedPointRampReconfigure(5);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&child->pos), 0x12);
    }
    if (effect->frame == TRAIL_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTrail)];
        child->startFrame = 0;
    }
    if (effect->frame == SWING_SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x1B);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
