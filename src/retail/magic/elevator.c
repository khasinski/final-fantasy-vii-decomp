//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include <psxsdk/inline_o.h>
#include <psxsdk/gtemac.h>

// A volley sweeps the glass lift: every shot breaks the round wall where it enters and where it
// leaves, and splinters fall from both holes.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 pad16[5];
} MagicVolleyEffect;

typedef struct {
    s16 life; // 0: free
    s16 pad2;
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR angles;
    SVECTOR spin;
} MagicSplinter;

typedef struct {
    MATRIX matrix;
    long otz;
    long flag;
} MagicSplinterWork;

// Missing from inline_o.h: the depth cueing value of the last point
#define gte_stdp(r1)                                                                                                   \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("swc2  $8,0($12)" : : : "$12", "$13", "$14", "$15", "memory");                                \
    }

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SPLINTER_WORK ((MagicSplinterWork*)0x1F800000)
#define SPLINTER_COUNT 600
#define SPLINTER_FRAMES 15
#define BURST_POINTS 8
#define VOLLEY_FRAMES 45
#define WALL_X -3300

extern MagicVolleyEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicLiftCenter;
extern SVECTOR g_MagicSplinterShape[3];
extern SpriteRenderDesc g_MagicFlash;
extern SVECTOR g_MagicOrigin;
extern SVECTOR g_MagicSplinterAngles;
extern VECTOR g_MagicSplinterScale;
extern s32 g_MagicGlassBroken;
extern SVECTOR g_MagicEntry;
extern SVECTOR g_MagicExit;
extern SVECTOR g_MagicShot;
extern s32 g_MagicMissed;
extern MagicSplinter g_MagicSplinters[SPLINTER_COUNT];
extern SVECTOR g_MagicGunPos;
extern s32 g_MagicShotSlope;
extern s32 g_MagicWallDistance;
extern s32 g_MagicGunX;
extern s32 g_MagicGunZ;

s32 BattlePositionToStereoPan(SVECTOR* pos);

void MagicDrawSplinter(MagicSplinter* splinter) {
    long* otz = &SPLINTER_WORK->otz;
    long* flag = &SPLINTER_WORK->flag;
    MATRIX* matrix;
    POLY_F3* poly;
    s32 color;

    RotMatrixYXZ(&splinter->angles, &SPLINTER_WORK->matrix);
    SPLINTER_WORK->matrix.t[0] = splinter->pos.vx;
    SPLINTER_WORK->matrix.t[1] = splinter->pos.vy;
    SPLINTER_WORK->matrix.t[2] = splinter->pos.vz;
    matrix = &SPLINTER_WORK->matrix;
    gte_CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    gte_SetRotMatrix(matrix);
    gte_SetTransMatrix(matrix);
    poly = g_MagicPrimBuffer;
    gte_ldv3(&g_MagicSplinterShape[0], &g_MagicSplinterShape[1], &g_MagicSplinterShape[2]);
    gte_rtpt();
    gte_stflg(flag);
    if (!(*flag & 0x60000)) {
        color = (splinter->life << 7) / SPLINTER_FRAMES;
        color = 0x22000000 | (color << 16) | (color << 8) | color;
        gte_avsz3();
        gte_stotz(otz);
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        *(s32*)&poly->r0 = color;
        *(s32*)poly = 0x04000000;
        AddPrim(&g_cDb->ot[*otz >> 2], poly);
        g_MagicPrimBuffer = poly + 1;
    }
    splinter->pos.vx += splinter->velocity.vx;
    splinter->pos.vy += splinter->velocity.vy;
    splinter->pos.vz += splinter->velocity.vz;
    splinter->velocity.vx = (splinter->velocity.vx * 3) >> 2;
    splinter->velocity.vy += 200;
    splinter->velocity.vz = (splinter->velocity.vz * 3) >> 2;
    splinter->life--;
    splinter->angles.vx += splinter->spin.vx;
    splinter->angles.vy += splinter->spin.vy;
    splinter->angles.vz += splinter->spin.vz;
}

void MagicUpdateSplinters(void) {
    MagicVolleyEffect* effect = CURRENT_EFFECT;
    s32 count = 0;
    s32 i;

    for (i = 0; i < SPLINTER_COUNT; i++) {
        if (g_MagicSplinters[i].life != 0) {
            MagicDrawSplinter(&g_MagicSplinters[i]);
            count++;
        }
    }
    if (count == 0 && g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
    }
}

// All splinters in use: the last one is taken over.
MagicSplinter* MagicAddSplinter(void) {
    s32 i;

    for (i = 0; i < SPLINTER_COUNT; i++) {
        if (g_MagicSplinters[i].life == 0) {
            g_MagicSplinters[i].life = SPLINTER_FRAMES;
            return &g_MagicSplinters[i];
        }
    }
}

void MagicDrawFlash(void) {
    MagicVolleyEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale << 5) >> 12);
    g_MagicFlash.frameIndex = (effect->frame + 4) | 0x8000;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    effect->pos.vy += 0;
    if (++effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
}

// A ragged star of light on the wall, bright in the middle.
void MagicDrawBurst(SVECTOR* pos) {
    SVECTOR direction;
    MATRIX matrix;
    SVECTOR points[BURST_POINTS];
    long depth;
    long flag;
    long otz;
    POLY_G3* poly;
    s32 radius;
    s32 i;

    direction.vx = pos->vx - g_MagicLiftCenter.vx;
    direction.vy = 0;
    direction.vz = pos->vz - g_MagicLiftCenter.vz;
    BattleMatrixFromDirection(&direction, &matrix);
    matrix.t[0] = pos->vx;
    matrix.t[1] = pos->vy;
    matrix.t[2] = pos->vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    for (i = 0; i < BURST_POINTS; i++) {
        radius = rand() % 500 + 1000;
        points[i].vx = (rsin(i << 9) * radius) >> 12;
        points[i].vy = (rcos(i << 9) * radius) >> 11;
        points[i].vz = 0;
    }
    poly = g_MagicPrimBuffer;
    for (i = 0; i < BURST_POINTS; i++) {
        *(s32*)poly = 0x06000000;
        gte_ldv3(&points[i], &points[(i + 1) & 7], &g_MagicOrigin);
        gte_rtpt();
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_stdp(&depth);
        gte_stflg(&flag);
        gte_avsz3();
        gte_stotz(&otz);
        *(s32*)&poly->r0 = 0x32000000;
        *(s32*)&poly->r1 = 0x30000000;
        *(s32*)&poly->r2 = 0x30808080;
        AddPrim(&g_cDb->ot[otz >> 2], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

void MagicBreakGlass(SVECTOR* pos, SVECTOR* direction) {
    SVECTOR unused;
    MATRIX matrix;
    MagicSplinter* splinter;
    MagicVolleyEffect* effect;
    s32 i;

    for (i = 0; i < 20; i++) {
        splinter = MagicAddSplinter();
        splinter->pos.vx = pos->vx;
        splinter->pos.vy = pos->vy;
        splinter->pos.vz = pos->vz;
        g_MagicSplinterAngles.vy = rand() % 0x700 - 0x380;
        g_MagicSplinterAngles.vx = rand() % 0x700 - 0x380;
        RotMatrixYXZ(&g_MagicSplinterAngles, &matrix);
        ScaleMatrix(&matrix, &g_MagicSplinterScale);
        ApplyMatrixSV(&matrix, direction, &splinter->velocity);
        splinter->angles.vx = splinter->angles.vy = splinter->angles.vz = 0;
        splinter->spin.vx = (rand() & 0x3FF) - 0x200;
        splinter->spin.vy = (rand() & 0x3FF) - 0x200;
        splinter->spin.vz = (rand() & 0x3FF) - 0x200;
    }
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
    effect->pos = *pos;
    effect->scale = 0x1000;
}

// Where the line of fire crosses the round wall, seen from above. -1: it misses the lift.
s32 MagicFindHoles(SVECTOR* direction, SVECTOR* entry, SVECTOR* exit) {
    s32 root;
    s32 distance;

    g_MagicShotSlope = ((direction->vx * g_MagicGunX + direction->vz * g_MagicGunZ) * 2) >> 12;
    root = g_MagicShotSlope * g_MagicShotSlope - (g_MagicWallDistance << 14);
    if (root < 0) {
        return -1;
    }
    root = SquareRoot0(root);
    distance = (-g_MagicShotSlope - root) / 2;
    entry->vx = g_MagicGunPos.vx + ((direction->vx * distance) >> 12);
    entry->vy = g_MagicGunPos.vy + ((direction->vy * distance) >> 12);
    entry->vz = g_MagicGunPos.vz + ((direction->vz * distance) >> 12);
    distance = (-g_MagicShotSlope + root) / 2;
    exit->vx = g_MagicGunPos.vx + ((direction->vx * distance) >> 12);
    exit->vy = g_MagicGunPos.vy + ((direction->vy * distance) >> 12);
    exit->vz = g_MagicGunPos.vz + ((direction->vz * distance) >> 12);
    return 0;
}

void MagicUpdateVolley(void) {
    MagicVolleyEffect* effect = CURRENT_EFFECT;
    MagicVolleyEffect* flash;
    s32 angle;
    s32 distance;

    if (effect->frame < VOLLEY_FRAMES) {
        angle = effect->frame * 0x500 / VOLLEY_FRAMES - 0x300;
        g_MagicShot.vx = rsin(angle);
        g_MagicShot.vy = rand() % 0x200 - 0x100;
        g_MagicShot.vz = rcos(angle);
        g_MagicMissed = MagicFindHoles(&g_MagicShot, &g_MagicEntry, &g_MagicExit);
        if (g_MagicMissed == 0) {
            MagicBreakGlass(&g_MagicEntry, &g_MagicShot);
            MagicBreakGlass(&g_MagicExit, &g_MagicShot);
            if (!(effect->frame & 1)) {
                MagicDrawBurst(&g_MagicEntry);
                MagicDrawBurst(&g_MagicExit);
            }
            if (g_MagicGlassBroken == 0) {
                BattleAkaoCommand(0x29, BattlePositionToStereoPan(&g_MagicEntry), 0x227);
                g_MagicGlassBroken = 1;
            }
        } else {
            distance = ((WALL_X - g_MagicGunPos.vx) << 12) / g_MagicShot.vx;
            g_MagicEntry.vz = g_MagicGunPos.vz + ((g_MagicShot.vz * distance) >> 12);
            if (g_MagicEntry.vz >= -3499 && g_MagicEntry.vz < 700) {
                g_MagicEntry.vx = WALL_X;
                g_MagicEntry.vy = g_MagicGunPos.vy + ((g_MagicShot.vy * distance) >> 12);
                flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                flash->pos = g_MagicEntry;
                flash->scale = 0x4000;
            }
            if (g_MagicGlassBroken == 0) {
                BattleAkaoCommand(0x28, BattlePositionToStereoPan(&g_MagicEntry), 0x1E7);
            }
        }
    }
    if (++effect->frame >= VOLLEY_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
