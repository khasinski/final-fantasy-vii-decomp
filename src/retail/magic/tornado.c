//! PSYQ=3.3 CC1=2.6.3

#include "tornado.h"

// WHIRL is the same effect, but draws the sparks at any depth (TORNADO_NO_CLIP) and starts with the colour in
// MagicDrawRibbon.
extern u8 g_MagicPages[2][MAGIC_PAGE_SIZE];

// Scratchpad work area
#define TRAIL_POINT ((SVECTOR*)0x1F800000)
#define TRAIL_ANGLES ((SVECTOR*)0x1F800008)

MagicTrail* MagicNewSpark(void) {
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicSparks[i].startFrame == EFFECT_DONE) {
            g_MagicSparks[i].startFrame = 0;
            g_MagicSparks[i].frame = 0;
            g_MagicSparks[i].head = 0;
            return &g_MagicSparks[i];
        }
    }
    return NULL;
}

#define TRAIL_FRAMES 50

// Three steps along the spiral, inwards and up; high above the ground it gets wider again.
#define MOVE_ALONG_SPIRAL(trail, point, angles, rotation, height, radius, old, i)                                      \
    if (!g_BattlePaused) {                                                                                             \
        for (i = 0; i < 3; i++) {                                                                                      \
            trail->angle += 0x25000 / trail->radius;                                                                   \
            height = trail->height -= 15000 / (trail->radius - 300);                                                   \
            old = trail->radius;                                                                                       \
            trail->radius = radius = height >> 3 >= -109 ? old - 100 - (height >> 4) : old + 10;                       \
            if (radius < 400) {                                                                                        \
                trail->radius = 400;                                                                                   \
            }                                                                                                          \
            point->vx = trail->radius;                                                                                 \
            point->vy = trail->height;                                                                                 \
            point->vz = 0;                                                                                             \
            angles->vx = 0;                                                                                            \
            angles->vz = 0;                                                                                            \
            angles->vy = trail->angle;                                                                                 \
            RotMatrixYXZ(angles, rotation);                                                                            \
            ApplyMatrixSV(rotation, point, point);                                                                     \
            trail->points[trail->head].vx = point->vx + g_MagicCenter.vx;                                              \
            trail->points[trail->head].vy = point->vy;                                                                 \
            trail->points[trail->head].vz = point->vz + g_MagicCenter.vz;                                              \
            trail->head = (trail->head + 1) & (TRAIL_POINTS - 1);                                                      \
        }                                                                                                              \
    }

// Moves the spark on, then draws a sprite on each of the last positions.
void MagicDrawSpark(MagicTrail* trail) {
    SVECTOR* point = TRAIL_POINT;
    SVECTOR* angles = TRAIL_ANGLES;
    MATRIX* rotation = (MATRIX*)0x1F800010;
    s32 height;
    s16 radius;
    s32 old;
    s32 i;
    s32 count;
    s32 index;
    s32 depth;

    MOVE_ALONG_SPIRAL(trail, point, angles, rotation, height, radius, old, i);
    count = trail->frame;
    if (count > 5) {
        count = 5;
    }
    index = (trail->head - count) & (TRAIL_POINTS - 1);
    for (i = 1; i < count; i++) {
#ifdef TORNADO_NO_CLIP
        BattleSetBillboardMatrix(&trail->points[index], 0x1000, 0);
#else
        depth = BattleSetBillboardMatrix(&trail->points[index], 0x1000, 0)->t[2];
        if (depth > 0 && depth < 30000)
#endif
        {
            g_MagicSparkSprite.r = g_MagicSparkSprite.g = g_MagicSparkSprite.b =
                (u32)(i * 128 / 5 * g_MagicLevel) >> 12;
            g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSparkSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
        index = (index + 1) & (TRAIL_POINTS - 1);
    }
    if (!g_BattlePaused) {
        if (++trail->frame > TRAIL_FRAMES) {
            trail->startFrame = EFFECT_DONE;
        }
    }
}

// The same spiral, drawn as a ribbon that gets brighter towards its head.
void MagicDrawRibbon(MagicTrail* trail) {
#ifdef TORNADO_NO_CLIP
    s32 color = 0x3A000000;
#endif
    SVECTOR* point = TRAIL_POINT;
    SVECTOR* angles = TRAIL_ANGLES;
    SVECTOR* v0 = (SVECTOR*)0x1F800010;
    SVECTOR* v1 = (SVECTOR*)0x1F800018;
    SVECTOR* v2 = (SVECTOR*)0x1F800020;
    SVECTOR* v3 = (SVECTOR*)0x1F800028;
    MATRIX* rotation = (MATRIX*)0x1F800030;
#ifndef TORNADO_NO_CLIP
    s32 color = 0x3A000000;
#endif
    POLY_G4* prim;
    s32 p;
    s32 flag;
    s32 otz;
    s32 level;
    s32 next;
    s32 height;
    s16 radius;
    s32 old;
    s32 i;
    s32 count;
    s32 index;

    MOVE_ALONG_SPIRAL(trail, point, angles, rotation, height, radius, old, i);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    count = trail->frame;
    if (count > TRAIL_POINTS) {
        count = TRAIL_POINTS;
    }
    index = (trail->head - count) & (TRAIL_POINTS - 1);
    for (i = 1; i < count; i++) {
        v0->vx = v1->vx = trail->points[index].vx;
        v0->vy = trail->points[index].vy - 25;
        v1->vy = trail->points[index].vy + 25;
        v0->vz = v1->vz = trail->points[index].vz;
        next = (index + 1) & (TRAIL_POINTS - 1);
        v2->vx = v3->vx = trail->points[next].vx;
        v2->vy = trail->points[next].vy - 25;
        v3->vy = trail->points[next].vy + 25;
        v2->vz = v3->vz = trail->points[next].vz;
        prim = g_MagicPrimBuffer;
        otz = RotAverage4(v0, v1, v2, v3, (s32*)&prim->x0, (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x3, &p,
                          &flag);
        if (!(flag & GTE_CLIP_FLAGS)) {
            prim->tag = 8 << 24;
            *(u32*)&prim->r0 = *(u32*)&prim->r1 = color;
            if (i == count - 1) {
                color = 0x3A000000;
            } else {
                level = (g_MagicLevel * 16) >> 12;
                color += (level << 16) | (level << 8) | level;
            }
            *(u32*)&prim->r2 = *(u32*)&prim->r3 = color;
            AddPrim(&g_cDb->ot[otz >> 2], prim);
            g_MagicPrimBuffer = prim + 1;
        }
        index = next;
    }
    if (!g_BattlePaused) {
        if (++trail->frame > TRAIL_FRAMES) {
            trail->startFrame = EFFECT_DONE;
        }
    }
}

MagicTrail* MagicNewRibbon(void) {
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicRibbons[i].startFrame == EFFECT_DONE) {
            g_MagicRibbons[i].startFrame = 0;
            g_MagicRibbons[i].frame = 0;
            g_MagicRibbons[i].head = 0;
            return &g_MagicRibbons[i];
        }
    }
    return NULL;
}

void MagicDrawSparks(void) {
    MagicTornadoEffect* effect = CURRENT_EFFECT;
    s32 count = 0;
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicSparks[i].startFrame != EFFECT_DONE) {
            MagicDrawSpark(&g_MagicSparks[i]);
            count++;
        }
    }
    if (effect->startFrame == 1 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawRibbons(void) {
    MagicTornadoEffect* effect = CURRENT_EFFECT;
    s32 count = 0;
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicRibbons[i].startFrame != EFFECT_DONE) {
            MagicDrawRibbon(&g_MagicRibbons[i]);
            count++;
        }
    }
    if (effect->startFrame == 1 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        g_MagicRibbonFrame++;
    }
}

// The funnel, a lower and an upper half: it widens for 15 frames, then keeps growing while it fades.
void MagicDrawFunnel(void) {
    MATRIX* matrix = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    MagicTornadoEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 15) {
        g_MagicFunnel.color = frame * 128 / 15;
        scale->vx = scale->vz = frame * 0x1500 / 15;
        scale->vy = 0x1500;
    } else {
        frame -= 15;
        if (frame < 0) {
            g_MagicFunnel.color = 128;
            scale->vy = scale->vx = scale->vz = 0x1500;
        } else if (frame < 30) {
            g_MagicFunnel.color = -(frame * 128) / 30 + 128;
            scale->vy = scale->vx = scale->vz = frame * 0x1000 / 30 + 0x1500;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    RotMatrixYXZ(&g_MagicFunnelRotation, matrix);
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = 0;
    matrix->t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicFunnel.model = g_MagicFunnelTopModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFunnel, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicFunnel.model = g_MagicFunnelBottomModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFunnel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        g_MagicFunnelRotation.vy += 0x80;
        effect->frame++;
    }
}

// Darken the stage, feed the spiral for thirty frames, then let it fade.
void MagicUpdateTornado(void) {
    MagicTornadoEffect* effect = CURRENT_EFFECT;
    MagicTrail* trail;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 4) {
        g_MagicSparkTask = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)];
        g_MagicSparkTask->startFrame = 0;
        g_MagicRibbonTask = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRibbons)];
        g_MagicRibbonTask->startFrame = 0;
        g_MagicFunnelTask = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFunnel)];
        g_MagicFunnelTask->pos = g_MagicCenter;
    }
    if (effect->frame == 34) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 0) {
        BattleFixedPointRampUpdateInit(0x400, 4);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0;
    }
    frame = effect->frame - 4;
    if (frame >= 0) {
        if (frame < 30) {
            if (frame % 5 == 0) {
                trail = MagicNewRibbon();
                if (trail != NULL) {
                    trail->radius = rand() % 1000 + 5000;
                    trail->height = 0;
                    trail->angle = rand() & 0xFFF;
                }
            }
            trail = MagicNewSpark();
            if (trail != NULL) {
                trail->radius = rand() % 1000 + 5000;
                trail->height = 0;
                trail->angle = rand() & 0xFFF;
                trail->startFrame = 0;
            }
        } else {
            frame -= 30;
            if (frame < 15) {
                g_MagicLevel = -(frame * 0x1000) / 15 + 0x1000;
            } else {
                g_MagicSparkTask->startFrame = EFFECT_DONE;
                g_MagicRibbonTask->startFrame = EFFECT_DONE;
            }
        }
    }
    if (effect->frame == 49) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicTornadoEffect* effect;
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        g_MagicSparks[i].startFrame = EFFECT_DONE;
    }
    for (i = 0; i < TRAIL_COUNT; i++) {
        g_MagicRibbons[i].startFrame = EFFECT_DONE;
    }
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicCenter);
    g_MagicCenter.vy = 0;
    g_MagicLevel = 0x1000;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTornado)];
    effect->target = target;
    effect->caster = caster;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicCenter), 0x4E);
}

void MagicFlipPage(void) {
    MagicTornadoEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
}
