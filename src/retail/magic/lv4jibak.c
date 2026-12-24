//! PSYQ=3.3 CC1=2.6.3
#include "lv4jibak.h"
#include <psxsdk/inline_c.h>

extern SpriteRenderDesc g_MagicSpark;

// The life of an arc, in frames
#define ARC_BRIGHT_FRAME 7
#define ARC_SHRINK_FRAME 11 // from here it loses one piece a frame
#define ARC_SPARK_FRAMES 4
#define ARC_WAIT_FRAMES 5
#define ARC_END_FRAMES 8

#define SPIKE_COUNT 40
#define SPARK_LAST_FRAME 11

void MagicDrawArc(ArcWork* work, MagicArc* arc, s32 color);
void MagicDrawArcSpikes(ArcWork* work, MagicArc* arc);
void MagicDrawArcSegment(ArcWork* work, ArcNode* node, s32 color);
void MagicProjectArcNode(ArcWork* work, ArcNode* node, s16 width);

void MagicDrawSpark(void) {
    MagicArcEffect* effect = CURRENT_EFFECT;

    g_MagicSpark.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->radius, -(effect->radius >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= SPARK_LAST_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateArc(void) {
    MagicArcEffect* effect = CURRENT_EFFECT;
    MagicArcEffect* child;
    MagicArc* arc = &g_MagicArcs[effect->arc];
    ArcWork* work = ARC_WORK;
    s32 radius;
    s32 scale;
    s32 color;
    s32 i;

    switch (effect->state) {
    case ARC_FADE_IN:
        arc->first = 0;
        color = effect->frame * 0x60606;
        if (effect->frame >= ARC_BRIGHT_FRAME) {
            effect->state = ARC_HOLD;
        }
        break;
    case ARC_HOLD:
        color = 0x303030;
        arc->first = 0;
        if (effect->frame >= ARC_SHRINK_FRAME) {
            effect->state = ARC_SHRINK;
        }
        break;
    case ARC_SHRINK:
        color = 0x303030;
        arc->first = effect->frame - ARC_SHRINK_FRAME;
        if (arc->count == arc->first) {
            effect->state = ARC_SPARK;
            effect->timer = effect->frame + ARC_SPARK_FRAMES;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), SFX_RAGE_BOMBER);
        }
        break;
    case ARC_SPARK:
        if (!g_BattlePaused) {
            radius = effect->radius;
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                child->pos = effect->pos;
                child->pos.vx += rand() % (radius * 2) - radius;
                child->pos.vy += rand() % (radius * 2) - radius;
                child->pos.vz += rand() % (radius * 2) - radius;
                scale = rand() % 0x1000 + 0x800;
                child->radius = (effect->size * scale) >> 12;
            }
        }
        if (effect->frame >= effect->timer) {
            effect->state = ARC_WAIT;
            effect->timer += ARC_WAIT_FRAMES;
        }
        break;
    case ARC_WAIT:
        if (effect->frame >= effect->timer) {
            effect->state = ARC_HIT;
        }
        break;
    case ARC_HIT:
        if (!g_BattlePaused) {
            BattleQueueTargetImpact(effect->target);
            effect->state = ARC_END;
            effect->timer += ARC_END_FRAMES;
        }
        break;
    case ARC_END:
        if (effect->frame >= effect->timer) {
            effect->startFrame = EFFECT_DONE;
        }
        break;
    }
    if (arc->count != arc->first) {
        MagicDrawArc(work, arc, color);
        if (effect->state == ARC_SHRINK) {
            MagicDrawArcSpikes(work, arc);
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Thin triangles shoot upwards and to all sides from where the arc begins now.
void MagicDrawArcSpikes(ArcWork* work, MagicArc* arc) {
    POLY_G3* prim;
    s32 length;
    s32 first;
    s32 i;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    first = arc->first;
    for (i = 0; i < SPIKE_COUNT; i++) {
        work->vectors[0].vx = rand() % 0x1000 - 0x800;
        work->vectors[0].vy = -(rand() % 0x800);
        work->vectors[0].vz = rand() % 0x1000 - 0x800;
        work->vectors[1].vx = -work->vectors[0].vy - work->vectors[0].vz;
        work->vectors[1].vy = work->vectors[0].vx - work->vectors[0].vz;
        work->vectors[1].vz = work->vectors[0].vx + work->vectors[0].vy;
        VectorNormal(&work->vectors[0], &work->vectors[0]);
        VectorNormal(&work->vectors[1], &work->vectors[1]);
        length = rand() % 180 + 400;
        work->points[0] = arc->nodes[first].pos;
        work->points[0].vx += (length * work->vectors[0].vx) >> 12;
        work->points[0].vy += (length * work->vectors[0].vy) >> 12;
        work->points[0].vz += (length * work->vectors[0].vz) >> 12;
        length >>= 3;
        work->points[1] = arc->nodes[first].pos;
        work->points[1].vx += (length * work->vectors[1].vx) >> 12;
        work->points[1].vy += (length * work->vectors[1].vy) >> 12;
        work->points[1].vz += (length * work->vectors[1].vz) >> 12;
        work->otz = RotTransPers3(&work->points[0], &work->points[1], &arc->nodes[first].pos, (long*)&prim->x0,
                                  (long*)&prim->x1, (long*)&prim->x2, (long*)&work->p, (long*)&work->flag);
        PRIM_WORD(prim->r0) = 0x02030A;
        PRIM_WORD(prim->r1) = work->vectors[0].vx & 0x1F1F3F;
        PRIM_WORD(prim->r2) = 0x0E0E24;
        setPolyG3(prim);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[work->otz >> 2], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
}

void MagicDrawArc(ArcWork* work, MagicArc* arc, s32 color) {
    ArcNode* node;
    s32 i;
    s32 j;

    MagicProjectArcNode(work, &arc->nodes[arc->first], ARC_WIDTH);
    for (i = arc->first; i < arc->count; i++) {
        for (j = 0; j < 4; j++) {
            work->lastCorners[j] = work->corners[j];
        }
        node = &arc->nodes[i + 1];
        work->lastOtz = work->otz;
        MagicProjectArcNode(work, node, ARC_WIDTH);
        MagicDrawArcSegment(work, node, color);
    }
}

// The original passes `node`, but the function does not use it.
void MagicDrawArcSegment(ArcWork* work, ArcNode* node, s32 color) {
    DR_MODE* mode;
    POLY_F4* prim;
    s32 otz;
    s32 next;
    s32 i;

    otz = (work->lastOtz + work->otz) >> 3;
    if (otz < 0) {
        return;
    }
    mode = g_MagicPrimBuffer;
    SetDrawMode(mode, 0, 1, BLEND_ADD, NULL);
    addPrim(&g_cDb->ot[otz], mode);
    mode++;
    prim = (POLY_F4*)mode;
    for (i = 0; i < 4; i = next, prim++) {
        next = i + 1;
        *(long*)&prim->x0 = work->corners[i];
        *(long*)&prim->x1 = work->corners[next & 3];
        *(long*)&prim->x2 = work->lastCorners[i];
        *(long*)&prim->x3 = work->lastCorners[next & 3];
        PRIM_WORD(prim->r0) = color;
        setPolyF4(prim);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[otz], prim);
    }
    mode = (DR_MODE*)prim;
    SetDrawMode(mode, 0, 1, BLEND_SUBTRACT, NULL);
    addPrim(&g_cDb->ot[otz], mode);
    mode++;
    g_MagicPrimBuffer = mode;
}

// Projects the four corners of the arc's cross-section at a node.
void MagicProjectArcNode(ArcWork* work, ArcNode* node, s16 width) {
    MagicRotateAboutAxis(node->angle, &work->local, &node->axis);
    work->local.t[0] = node->pos.vx;
    work->local.t[1] = node->pos.vy;
    work->local.t[2] = node->pos.vz;
    setVector(&work->points[0], 0, -width, 0);
    setVector(&work->points[1], width, 0, 0);
    setVector(&work->points[2], 0, width, 0);
    setVector(&work->points[3], -width, 0, 0);
    CompMatrix(&g_BattleWorldView.m, &work->local, &work->screen);
    gte_SetRotMatrix(&work->screen);
    gte_SetTransMatrix(&work->screen);
    gte_ldv3(&work->points[0], &work->points[1], &work->points[2]);
    gte_rtpt();
    gte_stsxy3(&work->corners[0], &work->corners[1], &work->corners[2]);
    gte_ldv0(&work->points[3]);
    gte_rtps();
    gte_stsxy(&work->corners[3]);
    gte_avsz4();
    gte_stotz(&work->otz);
}
