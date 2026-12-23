//! PSYQ=3.5
#include "effect.h"
#include "move_prim.h"

#define FLAME_FRAMES 9

typedef struct {
    MATRIX mat;
    VECTOR scale;
} IfleetRingWork;

// A thing that moves on its own: a spark, a flame of the breath, a ring.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a ring: its rotation
    s16 scale;
    s16 pad16[5];
} IfleetEffect;

// A shock wave or a flame of the ground.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 width;
    s16 height;
    s16 pad10[8];
} IfleetScaledEffect;

extern IfleetEffect g_BattleEffectSlots[];
extern MATRIX g_MagicPlace;
extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicPillarModel;
extern MATRIX g_MagicPillarMat;
extern ModelRenderDesc g_MagicShockModel;
extern MATRIX g_MagicShockMat;
extern MATRIX g_MagicFlameMat;
extern SpriteRenderDesc g_MagicFlameDesc;
extern SpriteAnim* g_MagicFlameAnims[FLAME_FRAMES];
extern ModelRenderDesc g_MagicRingModel;
extern IfleetRingWork* g_MagicRingWork;
extern void* g_BattlePrim;

#define COCOON_VERTICES 202
#define COCOON_SHAPES 9
#define FRAMES_PER_SHAPE 4

extern SVECTOR g_MagicCocoonVertices[COCOON_VERTICES];  // of the model that is drawn
extern SVECTOR* g_MagicCocoonShapes[COCOON_SHAPES];     // what it turns into, one after another
extern SVECTOR* g_MagicCocoonSteps;                     // how far each vertex moves in a frame
extern ModelRenderDesc g_MagicCocoon;
extern ModelRenderDesc g_MagicCocoonGlow;
extern MATRIX g_MagicCocoonMat;

#define INNER_SCALE 0x1A00
#define OUTER_SCALE 0x1C00

extern ModelRenderDesc g_MagicShell;
extern SVECTOR g_MagicShellAngles;

void ScaleMatrixL(MATRIX* matrix, VECTOR* scale);

#define CHARGE_VERTICES 137
#define VIEW_MATRIX ((MATRIX*)0x1F800020)

extern ModelRenderDesc g_MagicCharge;
extern MATRIX g_MagicChargeMat;
extern SVECTOR g_MagicChargeVertices[CHARGE_VERTICES]; // of the model

#define SCRATCH_MAT ((MATRIX*)0x1F800000)

#define VIEW_WIDTH 320
#define VIEW_HEIGHT 166
#define STRIP_HEIGHT 8
#define LEFT_WIDTH 255
#define RIGHT_WIDTH (VIEW_WIDTH - LEFT_WIDTH)
#define TOP_HEIGHT (RIGHT_TOP_STRIPS * STRIP_HEIGHT)
#define BOTTOM_HEIGHT (VIEW_HEIGHT - TOP_HEIGHT)
#define LEFT_STRIPS 21         // the left columns, all rows
#define RIGHT_TOP_STRIPS 11    // the other columns, the upper rows
#define RIGHT_BOTTOM_STRIPS 10 // and the rows below
#define STRIP_COUNT (LEFT_STRIPS + RIGHT_TOP_STRIPS + RIGHT_BOTTOM_STRIPS)
#define FADE_LENGTH 5

#define POLY_FT4_TAG 0x09000000 // nine words
#define COLOR_WORD(prim) (*(u_long*)&(prim)->r0)

extern POLY_FT4* g_MagicStripBuffer; // two pages of STRIP_COUNT
extern RECT g_MagicHeatTextureRect;
extern u_long g_MagicHeatTexture[];
extern MagicMovePrim g_MagicScreenMoves[2][3];
extern POLY_FT4* g_MagicStrip;
extern POLY_FT4 g_MagicHeatVeil[2];

void BattleEnqueueLoadImage(RECT* rect, u_long* ptr);

typedef struct {
    VECTOR pos;
    long flag;
} IfleetFlightWork;

#define MOVE_BY(px, py, pz, x, y, z)                                                                                   \
    px += x;                                                                                                           \
    py += y;                                                                                                           \
    pz += z
#define MOVE_IFRIT(x, y, z) MOVE_BY(g_MagicIfritPos.vx, g_MagicIfritPos.vy, g_MagicIfritPos.vz, x, y, z)
#define MOVE_FIREBALL(x, y, z)                                                                                         \
    MOVE_BY(g_MagicFireballMat.t[0], g_MagicFireballMat.t[1], g_MagicFireballMat.t[2], x, y, z)

// The two parts of the dive.
#define DRAW_BACK_LENGTH 15
#define STRIKE_LENGTH 3

extern SVECTOR g_MagicIfritPos;
extern IfleetFlightWork* g_MagicFlightWork;
extern ModelRenderDesc g_MagicFireball;
extern SVECTOR g_MagicFireballAngles;
extern VECTOR g_MagicFireballScale;
extern MATRIX g_MagicFireballMat;
extern MATRIX* g_MagicFireballView;

#define MOUTH_BONE 5
#define SMOKE_COUNT 2 // puffs in a frame, one to each side

// Phases of the summon, in frames. MagicUpdateAttack walks through them.
#define DARKEN_LENGTH 4
#define COCOON_LENGTH 10
#define APPEAR_LENGTH 10
#define RISE_LENGTH 20
#define ROAR_LENGTH 50
#define PAUSE_LENGTH 21
#define BREATHE_LENGTH 29
#define DIVE_LENGTH 18
#define CHARGE_LENGTH 20
#define BURN_LENGTH 15
#define IMPACT_LENGTH 15

typedef struct {
    MATRIX matrix;
    VECTOR pos;
    long flag;
} IfleetMouthWork;

extern u_long g_MagicTexture[];
extern s16 g_MagicCameraScript1[];
extern s16 g_MagicCameraScript2[];
extern SVECTOR g_MagicPlaceAngles;
extern s32 g_MagicTargets;
extern SpriteRenderDesc g_MagicSmoke;
extern SVECTOR* g_MagicSmokeWork;
extern SVECTOR g_MagicSmokeVelocities[SMOKE_COUNT];
extern SVECTOR g_MagicMouthOffset;
extern IfleetMouthWork* g_MagicMouthWork;

void MagicSpawnCamera(s16* script, MATRIX* place, s32 actor);

// A yellow spark that slows down.
void MagicDrawSpark(void) {
    TILE* prim = g_BattlePrim;
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    long p;
    long flag;
    s32 otz;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    otz = RotTransPers(&effect->pos, (long*)&prim->x0, &p, &flag);
    if ((u16)prim->x0 < 320 && (u16)prim->y0 < 166) {
        if (!(flag & 0x60000)) {
            SetTile(prim);
            prim->r0 = 255;
            prim->g0 = rand();
            prim->b0 = 0;
            prim->w = 2;
            prim->h = 2;
            AddPrim(&g_cDb->ot[otz >> 2], prim);
            g_BattlePrim = prim + 1;
        }
        if (g_BattlePaused) {
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = effect->velocity.vx * 7 >> 3;
        effect->velocity.vy = effect->velocity.vy * 7 >> 3;
        effect->velocity.vz = effect->velocity.vz * 7 >> 3;
        if (--effect->frame != 0) {
            return;
        }
    }
    effect->startFrame = EFFECT_DONE;
}

// The ball of fire that Ifrit comes out of. It grows and changes its shape.
void MagicDrawCocoon(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    s32 frame = effect->frame;
    SVECTOR* shape;
    SVECTOR* vertex;
    s32 i;

    if (frame < COCOON_LENGTH) {
        g_MagicCocoonMat.m[0][0] = g_MagicCocoonMat.m[1][1] = g_MagicCocoonMat.m[2][2] = (frame << 12) / COCOON_LENGTH;
    } else {
        frame -= COCOON_LENGTH;
        if (frame < APPEAR_LENGTH + RISE_LENGTH) {
            g_MagicCocoonMat.m[0][0] = g_MagicCocoonMat.m[1][1] = g_MagicCocoonMat.m[2][2] = 0x1000;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    CompMatrix(&g_MagicPlace, &g_MagicCocoonMat, scratch);
    CompMatrix(&g_BattleWorldView.m, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCocoon, g_cDb->ot, 12, g_BattlePrim);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCocoonGlow, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    BattleAddDrawModePrim((u_long*)&g_cDb->ot[0xFFF], 0x40);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < COCOON_SHAPES * FRAMES_PER_SHAPE) {
            if (frame % FRAMES_PER_SHAPE == 0) {
                shape = g_MagicCocoonShapes[frame / FRAMES_PER_SHAPE];
                vertex = g_MagicCocoonVertices;
                for (i = 0; i < COCOON_VERTICES; i++) {
                    g_MagicCocoonSteps[i].vx = (shape->vx - vertex->vx) / FRAMES_PER_SHAPE;
                    g_MagicCocoonSteps[i].vy = (shape->vy - vertex->vy) / FRAMES_PER_SHAPE;
                    g_MagicCocoonSteps[i].vz = (shape->vz - vertex->vz) / FRAMES_PER_SHAPE;
                    shape++;
                    vertex++;
                }
            }
            vertex = g_MagicCocoonVertices;
            for (i = 0; i < COCOON_VERTICES; i++) {
                vertex->vx += g_MagicCocoonSteps[i].vx;
                vertex->vy += g_MagicCocoonSteps[i].vy;
                vertex->vz += g_MagicCocoonSteps[i].vz;
                vertex++;
            }
        }
        effect->frame++;
    }
}

void MagicDrawPillar(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    s32 frame = effect->frame;

    if (frame < 10) {
        g_MagicPillarModel.color = 0;
        g_MagicPillarMat.m[0][0] = g_MagicPillarMat.m[2][2] = (frame * 0x800) / 10 + 0x2000;
        g_MagicPillarMat.m[1][1] = (frame * 0x3000) / 10;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicPillarMat.m[0][0] = g_MagicPillarMat.m[2][2] = 0x2800;
            g_MagicPillarMat.m[1][1] = 0x3000;
            g_MagicPillarModel.color = (frame << 12) / 5;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    CompMatrix(&g_MagicPlace, &g_MagicPillarMat, scratch);
    CompMatrix(&g_BattleWorldView.m, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicPillarModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Two shells of fire around Ifrit, which rise, then grow and fade out.
void MagicDrawShells(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    VECTOR* inner = (VECTOR*)0x1F800020;
    VECTOR* outer = (VECTOR*)0x1F800030;
    s32 frame = effect->frame;
    s32 height;
    s32 growth;
    s32 size;
    s32 fade;

    if (frame < APPEAR_LENGTH + RISE_LENGTH) {
        inner->vx = inner->vy = inner->vz = INNER_SCALE;
        outer->vx = outer->vy = outer->vz = OUTER_SCALE;
        g_MagicShell.color = 0;
        height = -(frame * 2000) / (APPEAR_LENGTH + RISE_LENGTH) - 1200;
    } else {
        frame -= APPEAR_LENGTH + RISE_LENGTH;
        if (frame < ROAR_LENGTH) {
            growth = frame * 0x5000 / ROAR_LENGTH + 0x1000;
            inner->vy = growth * INNER_SCALE >> 12;
            outer->vx = growth * OUTER_SCALE >> 12;
            fade = (frame << 12) / ROAR_LENGTH;
            size = fade + 0x1000;
            inner->vx = inner->vz = size * INNER_SCALE >> 12;
            outer->vy = outer->vz = size * OUTER_SCALE >> 12;
            g_MagicShell.color = fade;
            height = -3200;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    SetFarColor(0, 0, 0);
    g_MagicShellAngles.vy = effect->frame * 0x40;
    RotMatrixYXZ(&g_MagicShellAngles, scratch);
    ScaleMatrixL(scratch, inner);
    scratch->t[0] = 0;
    scratch->t[1] = height;
    scratch->t[2] = 0;
    CompMatrix(&g_MagicView, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_BattlePrim);
    g_MagicShellAngles.vy = effect->frame * 0x40;
    RotMatrixYXZ(&g_MagicShellAngles, scratch);
    ScaleMatrixL(scratch, outer);
    scratch->t[0] = 0;
    scratch->t[1] = height;
    scratch->t[2] = 0;
    CompMatrix(&g_MagicView, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawShockwave(void) {
    IfleetScaledEffect* effect = (IfleetScaledEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicShockModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 5) {
            g_MagicShockModel.color = (frame << 12) / 5;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    g_MagicShockMat.m[0][0] = g_MagicShockMat.m[1][1] = ((effect->width - 0x300) * effect->frame) / 10 + 0x300;
    g_MagicShockMat.m[2][2] = ((effect->height - 0x300) * effect->frame) / 10 + 0x300;
    g_MagicShockMat.t[0] = effect->pos.vx;
    g_MagicShockMat.t[1] = effect->pos.vy;
    g_MagicShockMat.t[2] = effect->pos.vz;
    CompMatrix(&g_MagicView, &g_MagicShockMat, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShockModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The wall of fire that Ifrit pushes over the targets. Sparks and shock waves come off it.
void MagicDrawCharge(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* placeMatrix = (MATRIX*)0x1F800000;
    SVECTOR* direction = (SVECTOR*)0x1F800040;
    VECTOR* place = (VECTOR*)0x1F800048;
    s32 frame = effect->frame;
    IfleetEffect* child;
    SVECTOR* vertex;
    long flag;
    s32 i;

    if (frame < CHARGE_LENGTH) {
        g_MagicChargeMat.m[2][2] = -(frame * 0x1500 / CHARGE_LENGTH + 0x300);
        g_MagicChargeMat.t[2] = frame * 1500 - 5000;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    CompMatrix(&g_MagicPlace, &g_MagicChargeMat, placeMatrix);
    CompMatrix(&g_BattleWorldView.m, placeMatrix, VIEW_MATRIX);
    SetRotMatrix(VIEW_MATRIX);
    SetTransMatrix(VIEW_MATRIX);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCharge, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (effect->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShockwave)];
            child->pos.vx = g_MagicChargeMat.t[0];
            child->pos.vy = g_MagicChargeMat.t[1];
            child->pos.vz = g_MagicChargeMat.t[2] - 1000;
            child->velocity.vx = rand() % 256 + 0x300;
            child->velocity.vy = rand() % 512 + 0x400;
        }
        SetRotMatrix(placeMatrix);
        SetTransMatrix(placeMatrix);
        for (i = 0; i < 15; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            vertex = g_MagicChargeVertices;
            vertex += rand() % CHARGE_VERTICES;
            RotTrans(vertex, place, &flag);
            child->pos.vx = place->vx;
            child->pos.vy = place->vy;
            child->pos.vz = place->vz;
            direction->vx = vertex->vx / 2;
            direction->vy = vertex->vy / 2;
            direction->vz = rand() % 50;
            ApplyRotMatrix(direction, place);
            child->velocity.vx = place->vx;
            child->velocity.vy = place->vy;
            child->velocity.vz = place->vz;
            child->frame = 15;
        }
        effect->frame++;
    }
}

void MagicDrawFlame(void) {
    IfleetScaledEffect* effect = (IfleetScaledEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicFlameMat.t[0] = effect->pos.vx;
    g_MagicFlameMat.t[1] = 0;
    g_MagicFlameMat.t[2] = effect->pos.vz;
    g_MagicFlameMat.m[2][0] = effect->width;
    g_MagicFlameMat.m[1][1] = effect->height;
    CompMatrix(&g_MagicView, &g_MagicFlameMat, SCRATCH_MAT);
    SetRotMatrix(SCRATCH_MAT);
    SetTransMatrix(SCRATCH_MAT);
    g_MagicFlameDesc.frames = g_MagicFlameAnims[(s16)(effect->frame % FLAME_FRAMES)];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlameDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= FLAME_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnFlames(void) {
    IfleetScaledEffect* effect = (IfleetScaledEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    IfleetScaledEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            child = (IfleetScaledEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
            child->pos.vx = rand() % 6000 - 3000;
            child->pos.vz = rand() % 10000;
            child->width = rand() % 0x1000 + 0x1800;
            child->height = rand() % 0x1000 + 0x1800;
        }
        effect->frame++;
        if (effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The heat of the fire: for ten frames a red copy of the picture lies over the scene, cut into strips that
// swing sideways.
void MagicDrawHeat(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;
    s32 i;
    s32 j;
    s32 top;
    s32 bottom;
    s16 x;
    u8 level;

    if (effect->frame == 0) {
        BattleEnqueueLoadImage(&g_MagicHeatTextureRect, g_MagicHeatTexture);
        for (i = 0; i < 2; i++) {
            g_MagicStrip = &g_MagicStripBuffer[i * STRIP_COUNT];
            for (j = 0; j < LEFT_STRIPS; j++) {
                top = j * STRIP_HEIGHT;
                bottom = j < LEFT_STRIPS - 1 ? (j + 1) * STRIP_HEIGHT : VIEW_HEIGHT;
                g_MagicStrip->tag = POLY_FT4_TAG;
                COLOR_WORD(g_MagicStrip) = 0x2E8080FF;
                g_MagicStrip->tpage = 0x10C;
                g_MagicStrip->u0 = g_MagicStrip->u2 = 0;
                g_MagicStrip->u1 = g_MagicStrip->u3 = LEFT_WIDTH;
                g_MagicStrip->v0 = g_MagicStrip->v1 = top;
                g_MagicStrip->v2 = g_MagicStrip->v3 = bottom;
                g_MagicStrip->y0 = g_MagicStrip->y1 = top;
                g_MagicStrip->y2 = g_MagicStrip->y3 = bottom;
                g_MagicStrip++;
            }
            for (j = 0; j < RIGHT_TOP_STRIPS; j++) {
                top = j * STRIP_HEIGHT;
                bottom = (j + 1) * STRIP_HEIGHT;
                g_MagicStrip->tag = POLY_FT4_TAG;
                COLOR_WORD(g_MagicStrip) = 0x2E8080FF;
                g_MagicStrip->tpage = 0x10C;
                g_MagicStrip->u0 = g_MagicStrip->u2 = 0;
                g_MagicStrip->u1 = g_MagicStrip->u3 = RIGHT_WIDTH;
                g_MagicStrip->v0 = g_MagicStrip->v1 = top + VIEW_HEIGHT;
                g_MagicStrip->v2 = g_MagicStrip->v3 = bottom + VIEW_HEIGHT;
                g_MagicStrip->y0 = g_MagicStrip->y1 = top;
                g_MagicStrip->y2 = g_MagicStrip->y3 = bottom;
                g_MagicStrip++;
            }
            for (j = 0; j < RIGHT_BOTTOM_STRIPS; j++) {
                top = j * STRIP_HEIGHT;
                bottom = j < RIGHT_BOTTOM_STRIPS - 1 ? (j + 1) * STRIP_HEIGHT : BOTTOM_HEIGHT;
                g_MagicStrip->tag = POLY_FT4_TAG;
                COLOR_WORD(g_MagicStrip) = 0x2E8080FF;
                g_MagicStrip->tpage = 0x10C;
                g_MagicStrip->u0 = g_MagicStrip->u2 = RIGHT_WIDTH;
                g_MagicStrip->u1 = g_MagicStrip->u3 = RIGHT_WIDTH * 2;
                g_MagicStrip->v0 = g_MagicStrip->v1 = top + VIEW_HEIGHT;
                g_MagicStrip->v2 = g_MagicStrip->v3 = bottom + VIEW_HEIGHT;
                g_MagicStrip->y0 = g_MagicStrip->y1 = top + TOP_HEIGHT;
                g_MagicStrip->y2 = g_MagicStrip->y3 = bottom + TOP_HEIGHT;
                g_MagicStrip++;
            }
            g_MagicScreenMoves[i][0].to.x = 0x300;
            g_MagicScreenMoves[i][0].to.y = 0;
            g_MagicScreenMoves[i][0].to.w = 256;
            g_MagicScreenMoves[i][0].to.h = VIEW_HEIGHT;
            g_MagicScreenMoves[i][1].to.x = 0x300;
            g_MagicScreenMoves[i][1].to.y = VIEW_HEIGHT;
            g_MagicScreenMoves[i][1].to.w = RIGHT_WIDTH;
            g_MagicScreenMoves[i][1].to.h = TOP_HEIGHT;
            g_MagicScreenMoves[i][1].fromX = LEFT_WIDTH;
            g_MagicScreenMoves[i][2].to.x = 0x300 + RIGHT_WIDTH;
            g_MagicScreenMoves[i][2].to.y = VIEW_HEIGHT;
            g_MagicScreenMoves[i][2].to.w = RIGHT_WIDTH;
            g_MagicScreenMoves[i][2].to.h = BOTTOM_HEIGHT;
            g_MagicScreenMoves[i][2].fromX = LEFT_WIDTH;
            g_MagicHeatVeil[i].tag = POLY_FT4_TAG;
            COLOR_WORD(&g_MagicHeatVeil[i]) = 0x2E000000;
            g_MagicHeatVeil[i].tpage = 0x12C;
            g_MagicHeatVeil[i].u0 = g_MagicHeatVeil[i].u1 = g_MagicHeatVeil[i].u2 = g_MagicHeatVeil[i].u3 = 255;
            g_MagicHeatVeil[i].v0 = g_MagicHeatVeil[i].v1 = g_MagicHeatVeil[i].v2 = g_MagicHeatVeil[i].v3 = 255;
            g_MagicHeatVeil[i].x0 = g_MagicHeatVeil[i].x2 = 0;
            g_MagicHeatVeil[i].x1 = g_MagicHeatVeil[i].x3 = VIEW_WIDTH;
            g_MagicHeatVeil[i].y0 = g_MagicHeatVeil[i].y1 = 0;
            g_MagicHeatVeil[i].y2 = g_MagicHeatVeil[i].y3 = VIEW_HEIGHT;
        }
    }
    frame = effect->frame;
    if (frame < FADE_LENGTH) {
        level = frame * 127 / FADE_LENGTH + 128;
    } else if ((frame -= FADE_LENGTH) < FADE_LENGTH) {
        level = frame * -127 / FADE_LENGTH + LEFT_WIDTH;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    SET_MOVE_PRIM(&g_MagicScreenMoves[g_dbIndex][0]);
    g_MagicScreenMoves[g_dbIndex][0].fromX = 0;
    g_MagicScreenMoves[g_dbIndex][0].fromY = (g_dbIndex ^ 1) * 240;
    AddPrim(&g_cDb->otFront[1], &g_MagicScreenMoves[g_dbIndex][0]);
    SET_MOVE_PRIM(&g_MagicScreenMoves[g_dbIndex][1]);
    g_MagicScreenMoves[g_dbIndex][1].fromY = (g_dbIndex ^ 1) * 240;
    AddPrim(&g_cDb->otFront[1], &g_MagicScreenMoves[g_dbIndex][1]);
    SET_MOVE_PRIM(&g_MagicScreenMoves[g_dbIndex][2]);
    g_MagicScreenMoves[g_dbIndex][2].fromY = (g_dbIndex ^ 1) * 240 + TOP_HEIGHT;
    AddPrim(&g_cDb->otFront[1], &g_MagicScreenMoves[g_dbIndex][2]);
    AddPrim(&g_cDb->otFront[1], &g_MagicHeatVeil[g_dbIndex]);
    if (effect->frame != 0) {
        g_MagicStrip = &g_MagicStripBuffer[g_dbIndex * STRIP_COUNT];
        for (i = 0; i < LEFT_STRIPS; i++) {
            top = i * STRIP_HEIGHT;
            bottom = i < LEFT_STRIPS - 1 ? (i + 1) * STRIP_HEIGHT : VIEW_HEIGHT;
            g_MagicStrip->r0 = level;
            x = (rsin((top + effect->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x0 = x;
            g_MagicStrip->x1 = x + LEFT_WIDTH;
            x = (rsin((bottom + effect->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x2 = x;
            g_MagicStrip->x3 = x + LEFT_WIDTH;
            AddPrim(&g_cDb->otFront[1], g_MagicStrip);
            g_MagicStrip++;
        }
        for (i = 0; i < RIGHT_TOP_STRIPS; i++) {
            top = i * STRIP_HEIGHT;
            bottom = (i + 1) * STRIP_HEIGHT;
            g_MagicStrip->r0 = level;
            x = (rsin((top + effect->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x0 = x + LEFT_WIDTH;
            g_MagicStrip->x1 = x + VIEW_WIDTH;
            x = (rsin((bottom + effect->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x2 = x + LEFT_WIDTH;
            g_MagicStrip->x3 = x + VIEW_WIDTH;
            AddPrim(&g_cDb->otFront[1], g_MagicStrip);
            g_MagicStrip++;
        }
        for (i = 0; i < RIGHT_BOTTOM_STRIPS; i++) {
            top = i * STRIP_HEIGHT + TOP_HEIGHT;
            bottom = i < RIGHT_BOTTOM_STRIPS - 1 ? (i + 1) * STRIP_HEIGHT + TOP_HEIGHT : VIEW_HEIGHT;
            g_MagicStrip->r0 = level;
            x = (rsin((top + effect->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x0 = x + LEFT_WIDTH;
            g_MagicStrip->x1 = x + VIEW_WIDTH;
            x = (rsin((bottom + effect->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x2 = x + LEFT_WIDTH;
            g_MagicStrip->x3 = x + VIEW_WIDTH;
            AddPrim(&g_cDb->otFront[1], g_MagicStrip);
            g_MagicStrip++;
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Moves Ifrit: up, hover, back, and forward over the targets.
void MagicMoveIfrit(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < APPEAR_LENGTH + RISE_LENGTH) {
        g_MagicIfritPos.vy = -(frame * 2000) / (APPEAR_LENGTH + RISE_LENGTH);
    } else {
        frame -= APPEAR_LENGTH + RISE_LENGTH;
        if (frame >= ROAR_LENGTH + PAUSE_LENGTH + BREATHE_LENGTH) {
            frame -= ROAR_LENGTH + PAUSE_LENGTH + BREATHE_LENGTH;
            if (frame < DRAW_BACK_LENGTH) {
                MOVE_IFRIT(0, -10, -20);
            } else {
                frame -= DRAW_BACK_LENGTH;
                if (frame < STRIKE_LENGTH) {
                    MOVE_IFRIT(0, 1000, 2000);
                } else {
                    frame -= STRIKE_LENGTH;
                    if (frame < CHARGE_LENGTH) {
                        g_MagicIfritPos.vx = 0;
                        g_MagicIfritPos.vy = 500;
                        g_MagicIfritPos.vz = frame * 1500 - 5000;
                    } else {
                        effect->startFrame = EFFECT_DONE;
                        return;
                    }
                }
            }
        }
    }
    SetRotMatrix(&g_MagicPlace);
    SetTransMatrix(&g_MagicPlace);
    RotTrans(&g_MagicIfritPos, &g_MagicFlightWork->pos, &g_MagicFlightWork->flag);
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx = g_MagicFlightWork->pos.vx;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy = g_MagicFlightWork->pos.vy;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz = g_MagicFlightWork->pos.vz;
    effect->frame++;
}

// The fire around him while he draws back and dives. It flickers, and spins faster and faster.
void MagicDrawFireball(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 fade = ((effect->frame & 1) == 0) << 11;
    s32 frame = effect->frame;

    if (frame < DRAW_BACK_LENGTH) {
        fade = (fade - 0x1000) * frame / DRAW_BACK_LENGTH + 0x1000;
        if (!g_BattlePaused) {
            MOVE_FIREBALL(0, -10, -20);
        }
    } else {
        frame -= DRAW_BACK_LENGTH;
        if (frame < STRIKE_LENGTH) {
            fade = 0;
            if (!g_BattlePaused) {
                MOVE_FIREBALL(0, 1000, 2000);
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    RotMatrixYXZ(&g_MagicFireballAngles, &g_MagicFireballMat);
    ScaleMatrix(&g_MagicFireballMat, &g_MagicFireballScale);
    CompMatrix(&g_MagicView, &g_MagicFireballMat, g_MagicFireballView);
    SetRotMatrix(g_MagicFireballView);
    SetTransMatrix(g_MagicFireballView);
    SetFarColor(0, 0, 0);
    g_MagicFireball.color = fade;
    g_BattlePrim = BattleModelAddPrims(&g_MagicFireball, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        g_MagicFireballAngles.vz += effect->frame * 0x30 / DIVE_LENGTH + 0x10;
        g_MagicFireballScale.vz = effect->frame * 0x700 / DRAW_BACK_LENGTH + 0x100;
    }
}

void MagicDrawRing(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;
    s32 angle;
    s32 s;

    if (frame < 10) {
        g_MagicRingModel.color = (-(frame << 12)) / 10 + 0x1000;
    } else {
        frame -= 10;
        if (frame < 10) {
            g_MagicRingModel.color = (frame << 12) / 10;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    angle = (effect->frame << 12) / 20;
    s = (effect->scale * (((rsin(angle / 4) * 0x3000) >> 12) + 0x1000)) >> 12;
    g_MagicRingWork->scale.vx = g_MagicRingWork->scale.vz = s;
    g_MagicRingWork->scale.vy = effect->scale;
    RotMatrixYXZ(&effect->velocity, &g_MagicRingWork->mat);
    g_MagicRingWork->mat.t[0] = effect->pos.vx;
    g_MagicRingWork->mat.t[1] = effect->pos.vy;
    g_MagicRingWork->mat.t[2] = effect->pos.vz;
    ScaleMatrix(&g_MagicRingWork->mat, &g_MagicRingWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRingWork->mat, &g_MagicRingWork->mat);
    SetRotMatrix(&g_MagicRingWork->mat);
    SetTransMatrix(&g_MagicRingWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->velocity.vy += 0x80;
    }
}

// A puff of smoke that slows down and falls.
void MagicDrawSmoke(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicSmoke.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 16) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        ApplyMatrixSV(&g_MagicPlace, &effect->velocity, g_MagicSmokeWork);
        effect->pos.vx -= g_MagicSmokeWork->vx;
        effect->pos.vy += g_MagicSmokeWork->vy;
        effect->pos.vz -= g_MagicSmokeWork->vz;
        effect->velocity.vx = effect->velocity.vx * 15 >> 4;
        effect->velocity.vy = effect->velocity.vy * 15 >> 4;
        effect->velocity.vz = (effect->velocity.vz * 15 >> 4) + 5;
    }
}

// Plays the summon: starts each part of the scene at its frame.
void MagicUpdateAttack(void) {
    IfleetEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    IfleetEffect* child;
    EffectModelStartEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < DARKEN_LENGTH) {
        if (frame == 0) {
            BattleFixedPointRampUpdateInit(0x400, DARKEN_LENGTH);
            g_BattleStageFarColor.r = 0x80;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.b = 0;
        }
    } else if ((frame -= DARKEN_LENGTH) < COCOON_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawCocoon);
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1AC, 0x1AD, 0x1AE);
        }
    } else if ((frame -= COCOON_LENGTH) < APPEAR_LENGTH) {
        if (frame == 0) {
            event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->Pos.vx = g_MagicPlace.t[0];
            event->Pos.vy = g_MagicPlace.t[1];
            event->Pos.vz = g_MagicPlace.t[2];
            event->RotY = g_MagicPlaceAngles.vy ^ 0x800;
            BattleEffectRegister(MagicDrawPillar);
            BattleEffectRegister(MagicDrawShells);
            BattleEffectRegister(MagicMoveIfrit);
        }
    } else if ((frame -= APPEAR_LENGTH) < RISE_LENGTH) {
        // nothing new starts while he rises
    } else if ((frame -= RISE_LENGTH) < ROAR_LENGTH) {
        if (frame == 0) {
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1AF, 0x1B0, 0x1B1);
        }
        if (frame < 5) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            child->pos.vx = 0;
            child->pos.vy = rand() % 1000 - 3500;
            child->pos.vz = 0;
            child->velocity.vx = 0;
            child->velocity.vy = rand() & 0xFFF;
            child->velocity.vz = 0;
            child->scale = rand() % 128 + 0x180;
        }
    } else if ((frame -= ROAR_LENGTH) < PAUSE_LENGTH) {
        if (frame == 0) {
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1B2, 0x1B3, 0x1B4);
        }
    } else if ((frame -= PAUSE_LENGTH) < BREATHE_LENGTH) {
        BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                    &g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[MOUTH_BONE].m,
                                    &g_MagicMouthWork->matrix);
        SetRotMatrix(&g_MagicMouthWork->matrix);
        SetTransMatrix(&g_MagicMouthWork->matrix);
        RotTrans(&g_MagicMouthOffset, &g_MagicMouthWork->pos, &g_MagicMouthWork->flag);
        for (i = 0; i < SMOKE_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            child->pos.vx = g_MagicMouthWork->pos.vx;
            child->pos.vy = g_MagicMouthWork->pos.vy;
            child->pos.vz = g_MagicMouthWork->pos.vz;
            child->velocity.vx = g_MagicSmokeVelocities[i].vx + rand() % 10 - 5;
            child->velocity.vy = g_MagicSmokeVelocities[i].vy + rand() % 10 - 5;
            child->velocity.vz = g_MagicSmokeVelocities[i].vz + rand() % 10 - 5;
            child->scale = rand() % 512 + 0x200;
        }
    } else if ((frame -= BREATHE_LENGTH) < DIVE_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawFireball);
        }
    } else if ((frame -= DIVE_LENGTH) < CHARGE_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawCharge);
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1B5, 0x1B6, 0x1B7);
        }
    } else if ((frame -= CHARGE_LENGTH) < BURN_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnFlames);
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
        }
    } else if ((frame -= BURN_LENGTH) < IMPACT_LENGTH) {
        if (frame == 0) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            BattleEffectRegister(MagicDrawHeat);
        }
    } else {
        BattleFixedPointRampUpdateInit(0, DARKEN_LENGTH);
        g_BattleStageHideFlags = 0;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR* center = (SVECTOR*)0x1F800000;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicPlace.t[0] = g_MagicPlace.t[1] = 0;
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, center);
    if (center->vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlace.t[2] = center->vz + 5000;
        g_MagicPlaceAngles.vy = 0x800;
    } else {
        g_MagicPlace.t[2] = center->vz - 5000;
    }
    RotMatrixYXZ(&g_MagicPlaceAngles, &g_MagicPlace);
    BattleEffectRegister(MagicUpdateAttack);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraScript1, &g_MagicPlace, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraScript2, &g_MagicPlace, caster);
    }
    g_BattleStageHideFlags |= 8;
}
