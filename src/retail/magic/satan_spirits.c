//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"
#include "satan_ground.h"

// The way of one spirit, in the space of the scene.
typedef struct {
    s32 frame; // when it starts, -1 when it has
    SVECTOR start;
    SVECTOR target;
    SVECTOR secondTarget;
    VECTOR direction;
    s32 maxTurn;
    s32 speed;
    s32 secondMaxTurn;
} SatanPath;

extern SatanEffect g_BattleEffectSlots[];
extern s32 g_MagicSpiritModel[];
extern s32 g_MagicGlowModel[];
extern SatanPath g_MagicPaths[SATAN_SPIRITS];
extern VECTOR g_MagicSpiritFront;
extern SpriteRenderDesc g_MagicTrailSprite;
extern SVECTOR g_MagicTrails[SATAN_SPIRITS][SATAN_TRAIL_LENGTH];

extern void* g_BattleStageFirstPart;
extern DB g_db[2];
extern POLY_FT4 g_MagicGroundShade;
extern POLY_F4 g_MagicGroundClear;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];

// Draws a spirit and its trail. When it gets near its first target it goes on to the second.
void MagicDrawSpirit(void) {
    SVECTOR unusedRotation; // like `unused`, only in the stack frame
    MATRIX m;
    VECTOR scale;
    VECTOR ahead;
    VECTOR unused;
    SVECTOR target;
    SatanEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SatanSpirit* spirit = &g_MagicSpirits[effect->timer];
    SatanQueue* trail = &g_MagicQueues[effect->timer];
    ModelRenderDesc* desc;
    s32 i;
    s32 item;
    s32 size;
    u8 light;

    if (!g_BattlePaused) {
        MagicMoveSpirit(spirit);
        g_MagicTrails[effect->timer][trail->head] = spirit->pos;
        MagicPushQueue(trail, &g_MagicTrails[effect->timer][trail->head]);
    }
    switch (effect->phase) {
    case 0:
        if (spirit->flags & SPIRIT_ARRIVED) {
            ApplyMatrixSV(&g_MagicGroundMatrix, &g_MagicPaths[effect->path].secondTarget, &target);
            target.vx += g_MagicGroundMatrix.t[0];
            target.vy += g_MagicGroundMatrix.t[1];
            target.vz += g_MagicGroundMatrix.t[2];
            ahead.vx = target.vx - spirit->pos.vx;
            ahead.vy = 0;
            ahead.vz = target.vz - spirit->pos.vz;
            VectorNormal(&ahead, &ahead);
            i = 1200; // how far ahead; the original takes the counter of the trail for it too
            spirit->target.vx = spirit->pos.vx + ((ahead.vx * i) >> 12);
            spirit->target.vy = spirit->pos.vy;
            spirit->target.vz = spirit->pos.vz + ((ahead.vz * i) >> 12);
            spirit->maxTurn = g_MagicPaths[effect->path].secondMaxTurn;
            spirit->flags |= SPIRIT_NEAR;
            effect->phase = 1;
        }
        break;
    case 1:
        spirit->target.vy -= 5;
        break;
    }
    m = g_MagicGroundMatrix;
    MulMatrix2(&spirit->rotation, &m);
    m.t[0] = spirit->pos.vx;
    m.t[1] = spirit->pos.vy;
    m.t[2] = spirit->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&g_BattleWorldView.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    desc = (ModelRenderDesc*)0x1F800000;
    desc->model = g_MagicSpiritModel;
    desc->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->tpage = 0;
    desc->clut = 0;
    if (effect->frame >= 43) {
        item = effect->frame - 43; // frames of the fade so far
        desc->color = item * 341;
        light = 64 - item * 5;
    } else {
        desc->color = 0;
        light = 64;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrim);
    g_MagicTrailSprite.color.r = g_MagicTrailSprite.color.g = g_MagicTrailSprite.color.b = light;
    item = trail->tail;
    size = 8000;
    for (i = 0; i < trail->count; i++) {
        if (item >= SATAN_TRAIL_LENGTH) {
            item = 0;
        }
        g_MagicTrailSprite.frameIndex = i * 2;
        BattleSetBillboardMatrix(trail->items[item], size, -(size >> 4));
        item++;
        g_MagicPrim = BattleSpriteAnimAdd(&g_MagicTrailSprite, g_cDb->ot, 12, g_MagicPrim);
    }
    if (effect->frame >= 55) {
        effect->state = -1;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Lets the spirits go, each at its own time.
void MagicThrowSpirits(void) {
    SVECTOR pos;
    VECTOR direction;
    SatanEffect* effect;
    SatanEffect* added;
    s32 i;
    s32 spirit;

    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (effect->frame >= 0 && effect->frame < 10) {
        spirit = g_MagicSpiritCount;
        for (i = 0; i < SATAN_SPIRITS; i++) {
            if (g_MagicPaths[i].frame == effect->frame) {
                g_MagicPaths[i].frame = -1;
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpirit)];
                added->scale = 7045;
                added->path = i;
                added->phase = 0;
                added->timer = spirit;
                g_MagicSpirits[spirit].flags |= SPIRIT_LIMIT_TURN;
                ApplyMatrixSV(&g_MagicGroundMatrix, &g_MagicPaths[i].start, &pos);
                g_MagicSpirits[spirit].pos.vx = pos.vx + g_MagicGroundMatrix.t[0];
                g_MagicSpirits[spirit].pos.vy = pos.vy + g_MagicGroundMatrix.t[1];
                g_MagicSpirits[spirit].pos.vz = pos.vz + g_MagicGroundMatrix.t[2];
                ApplyMatrixSV(&g_MagicGroundMatrix, &g_MagicPaths[i].target, &pos);
                g_MagicSpirits[spirit].target.vx = pos.vx + g_MagicGroundMatrix.t[0];
                g_MagicSpirits[spirit].target.vy = pos.vy + g_MagicGroundMatrix.t[1];
                g_MagicSpirits[spirit].target.vz = pos.vz + g_MagicGroundMatrix.t[2];
                VectorNormal(&g_MagicPaths[i].direction, &direction);
                ApplyMatrixLV(&g_MagicGroundMatrix, &direction, &g_MagicSpirits[spirit].direction);
                g_MagicSpirits[spirit].maxTurn = g_MagicPaths[i].maxTurn;
                g_MagicSpirits[spirit].speed = g_MagicPaths[i].speed;
                g_MagicSpirits[spirit].nearDistance = 1200;
                ApplyMatrixLV(&g_MagicGroundMatrix, &g_MagicSpiritFront, &g_MagicSpirits[spirit].front);
                g_MagicTrails[spirit][0] = g_MagicSpirits[spirit].pos;
                MagicPushQueue(&g_MagicQueues[spirit], &g_MagicTrails[spirit][0]);
                spirit++;
            }
        }
        g_MagicSpiritCount = spirit;
    }
    if (effect->frame >= 12) {
        effect->state = -1;
    }
    effect->frame++;
}

#define PULL_CLOSER(pos)                                                                                               \
    VectorNormal(&(pos), &normal);                                                                                     \
    (pos).vx += (closer * normal.vx) >> 12;                                                                            \
    (pos).vy += (closer * normal.vy) >> 12;                                                                            \
    (pos).vz += (closer * normal.vz) >> 12

// Two glows beside each other, always turned to the camera and a little before what they belong to.
void MagicDrawGlows(void) {
    SVECTOR rotation;
    MATRIX m;
    VECTOR scale;
    VECTOR left;
    VECTOR right;
    VECTOR normal;
    SatanEffect* effect;
    ModelRenderDesc* desc;
    s32 closer;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    RotMatrix(&rotation, &m);
    left.vx = -870;
    left.vy = -1370;
    left.vz = -970;
    right.vx = 870;
    right.vy = -1370;
    right.vz = -970;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&m, &scale);
    ApplyMatrixLV(&g_MagicGroundMatrix, &left, &left);
    ApplyMatrixLV(&g_MagicGroundMatrix, &right, &right);
    left.vx += g_MagicGroundMatrix.t[0];
    left.vy += g_MagicGroundMatrix.t[1];
    left.vz += g_MagicGroundMatrix.t[2];
    right.vx += g_MagicGroundMatrix.t[0];
    right.vy += g_MagicGroundMatrix.t[1];
    right.vz += g_MagicGroundMatrix.t[2];
    ApplyMatrixLV(&g_BattleWorldView.m, &left, &left);
    ApplyMatrixLV(&g_BattleWorldView.m, &right, &right);
    left.vx += g_BattleWorldView.m.t[0];
    left.vy += g_BattleWorldView.m.t[1];
    left.vz += g_BattleWorldView.m.t[2];
    right.vx += g_BattleWorldView.m.t[0];
    right.vy += g_BattleWorldView.m.t[1];
    right.vz += g_BattleWorldView.m.t[2];
    closer = -(effect->scale >> 3);
    PULL_CLOSER(left);
    PULL_CLOSER(right);
    SetRotMatrix(&m);
    desc = (ModelRenderDesc*)0x1F800000;
    desc->model = g_MagicGlowModel;
    desc->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = 0;
    desc->clut = 0;
    SetFarColor(0, 0, 0);
    // The original copies the whole vector, pad included, and so runs into the scale.
    *(VECTOR*)m.t = left;
    SetTransMatrix(&m);
    g_MagicPrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrim);
    *(VECTOR*)m.t = right;
    SetTransMatrix(&m);
    g_MagicPrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrim);
    if (effect->frame >= 12) {
        effect->state = -1;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            effect->scale += effect->path;
        } else {
            effect->scale >>= 1;
        }
        effect->frame++;
    }
}

// Draws the ground of the stage from above into the texture of the ground that breaks up.
void MagicRenderGround(RECT* rect) {
    SVECTOR rotation;
    MATRIX m;
    VECTOR scale;
    s32 ox;
    s32 oy;
    s32 scaleX = 23;
    s32 scaleZ = 28;
    GroundWork* work;

    if (g_MagicSceneFlipped) {
        rotation.vx = 0x400;
        rotation.vy = 0x800;
        rotation.vz = 0;
        m.t[0] = g_MagicGroundMatrix.t[0] / scaleX;
        m.t[1] = -(g_MagicGroundMatrix.t[2] / scaleZ) - 5;
    } else {
        rotation.vx = 0x400;
        rotation.vy = 0;
        rotation.vz = 0;
        m.t[0] = -(g_MagicGroundMatrix.t[0] / scaleX);
        m.t[1] = g_MagicGroundMatrix.t[2] / scaleZ - 5;
    }
    m.t[2] = 0x200;
    RotMatrix(&rotation, &m);
    scale.vx = 0x1000 / scaleX;
    scale.vy = 1;
    scale.vz = 0x1000 / scaleZ;
    ScaleMatrix(&m, &scale);
    SetDrawEnv(&g_MagicDrawEnv, &g_db[g_dbIndex ^ 1].draw);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawEnv);
    AddPrim(&g_cDb->otFront[1], &g_MagicGroundShade);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(rect->w / 2, rect->h / 2);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    work = (GroundWork*)0x1F800000;
    work->model = g_BattleStageFirstPart;
    work->otLen = 0;
    work->flags = GROUND_BOTH_SIDES;
    work->prim = g_MagicPrim;
    work->ot = (u_long*)&g_cDb->otFront[1];
    SetFarColor(g_BattleStageFarColor.r, g_BattleStageFarColor.g, g_BattleStageFarColor.b);
    g_MagicPrim = MagicAddGround(work, 0x200);
    SetGeomOffset(ox, oy);
    AddPrim(&g_cDb->otFront[1], &g_MagicGroundClear);
    SetDrawArea(&g_MagicDrawArea, rect);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawArea);
    g_MagicDrawOffsetPos[0] = rect->x;
    g_MagicDrawOffsetPos[1] = rect->y;
    SetDrawOffset(&g_MagicDrawOffset, g_MagicDrawOffsetPos);
    AddPrim(&g_cDb->otFront[1], &g_MagicDrawOffset);
}
