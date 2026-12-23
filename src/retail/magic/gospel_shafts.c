//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

// After the beam, light comes down in shafts, with bright chunks that circle around the middle and a row of flares in
// front of the screen. Columns of light end it.
#define CHUNK_FRAMES 30
#define SHAFT_GROW_FRAMES 5
#define SHAFT_FADE_FRAMES 5
#define SHAFTS_FRAMES 20
#define FLARE_FRAMES 10
#define FLARE_FADE_FRAMES 5
#define COLUMN_GROW_FRAMES 5
#define COLUMN_FADE_FRAMES 10
#define COLUMN_WIDTH 0x3000
#define COLUMNS_FRAMES 15

// The renderers' variables, in the scratchpad.
typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicLightWork;

#define CHUNK_VERTICES 259
#define CHUNK_SHAPES 10


extern SVECTOR g_MagicChunkVertices[CHUNK_VERTICES];
extern SVECTOR* g_MagicChunkShapes[CHUNK_SHAPES];
extern MagicLightWork* g_MagicChunkWork;
extern ModelRenderDesc g_MagicChunk;

// The shape changes every frame while the chunk flies around the middle.
void MagicDrawChunk(void) {
    SVECTOR unused = {0, 0, 0, 0}; // the original reserves this space
    SVECTOR* vertex = g_MagicChunkVertices;
    MagicGospelEffect* effect = CURRENT_EFFECT;
    SVECTOR* source;
    s32 i;

    source = g_MagicChunkShapes[effect->startFrame];
    for (i = 0; i < CHUNK_VERTICES; i++) {
        *vertex++ = *source++;
    }
    RotMatrixYXZ(&effect->angles, &g_MagicChunkWork->matrix);
    g_MagicChunkWork->matrix.t[0] = effect->pos.vx * rsin(effect->angles.vy) >> 12;
    g_MagicChunkWork->matrix.t[1] = effect->pos.vy;
    g_MagicChunkWork->matrix.t[2] = effect->pos.vx * rcos(effect->angles.vy) >> 12;
    g_MagicChunkWork->scale.vx = g_MagicChunkWork->scale.vy = g_MagicChunkWork->scale.vz = 0x100;
    ScaleMatrix(&g_MagicChunkWork->matrix, &g_MagicChunkWork->scale);
    CompMatrix(&g_MagicView, &g_MagicChunkWork->matrix, &g_MagicChunkWork->matrix);
    SetRotMatrix(&g_MagicChunkWork->matrix);
    SetTransMatrix(&g_MagicChunkWork->matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicChunk, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= CHUNK_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->pos.vy += effect->pos.vz;
            effect->angles.vy += effect->spin;
            effect->startFrame = (effect->startFrame + 1) % CHUNK_SHAPES;
        }
    }
}

extern ModelRenderDesc g_MagicShaft;
extern MagicLightWork* g_MagicShaftWork;


void MagicDrawShaft(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;

    g_MagicShaftWork->scale.vy = g_MagicShaftWork->scale.vz = 0x1000;
    frame = effect->frame;
    if (frame < SHAFT_GROW_FRAMES) {
        g_MagicShaftWork->scale.vx = (frame * 0x1000 / SHAFT_GROW_FRAMES) * 0x1000 >> 12;
        g_MagicShaft.color = 0;
    } else if ((frame -= SHAFT_GROW_FRAMES) < SHAFT_FADE_FRAMES) {
        g_MagicShaftWork->scale.vx = 0x1000;
        g_MagicShaft.color = frame * 0x1000 / SHAFT_FADE_FRAMES;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->angles, &g_MagicShaftWork->matrix);
    g_MagicShaftWork->matrix.t[0] = effect->pos.vx;
    g_MagicShaftWork->matrix.t[1] = effect->pos.vy;
    g_MagicShaftWork->matrix.t[2] = effect->pos.vz;
    ScaleMatrix(&g_MagicShaftWork->matrix, &g_MagicShaftWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShaftWork->matrix, &g_MagicShaftWork->matrix);
    SetRotMatrix(&g_MagicShaftWork->matrix);
    SetTransMatrix(&g_MagicShaftWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShaft, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicAddShafts(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicGospelEffect* shaft;
    s32 angle;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 1; i++) {
            shaft = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShaft)];
            angle = rand() & 0xFFF;
            shaft->pos.vx = rsin(angle) * 500 >> 12;
            shaft->pos.vy = -10000;
            shaft->pos.vz = rcos(angle) * 500 >> 12;
            shaft->angles.vx = 0x200;
            shaft->angles.vy = angle;
            shaft->angles.vz = 0;
        }
        effect->frame++;
        if (effect->frame >= SHAFTS_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

extern ModelRenderDesc g_MagicFlare;
extern MATRIX g_MagicFlareMatrix;

// Flies the way of its angles and fades there.
void MagicDrawFlare(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 amount;

    frame = effect->frame;
    if (frame < FLARE_FRAMES) {
        amount = frame * 0x1000 / FLARE_FRAMES;
        g_MagicFlareMatrix.t[0] = effect->pos.vx + (effect->angles.vx * amount >> 12);
        g_MagicFlareMatrix.t[1] = effect->pos.vy + (effect->angles.vy * amount >> 12);
        g_MagicFlareMatrix.t[2] = effect->pos.vz + (effect->angles.vz * amount >> 12);
        g_MagicFlare.color = 0;
    } else if ((frame -= FLARE_FRAMES) < FLARE_FADE_FRAMES) {
        amount = frame * 0x1000 / FLARE_FADE_FRAMES;
        g_MagicFlareMatrix.t[0] = effect->pos.vx + effect->angles.vx;
        g_MagicFlareMatrix.t[1] = effect->pos.vy + effect->angles.vy;
        g_MagicFlareMatrix.t[2] = effect->pos.vz + effect->angles.vz;
        g_MagicFlare.color = amount;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicFlareMatrix.m[0][0] = g_MagicFlareMatrix.m[1][1] = g_MagicFlareMatrix.m[2][2] = effect->size;
    SetRotMatrix(&g_MagicFlareMatrix);
    SetTransMatrix(&g_MagicFlareMatrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlare, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

extern ModelRenderDesc g_MagicColumn;
extern MagicLightWork* g_MagicColumnWork;
extern s32 g_MagicColumnAngle;

void MagicDrawColumn(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;

    g_MagicColumnWork->scale.vy = g_MagicColumnWork->scale.vz = 0x2000;
    frame = effect->frame;
    if (frame < COLUMN_GROW_FRAMES) {
        frame = frame * 0x1000 / COLUMN_GROW_FRAMES;
        g_MagicColumnWork->scale.vx = frame * COLUMN_WIDTH >> 12;
        g_MagicColumn.color = 0;
    } else if ((frame -= COLUMN_GROW_FRAMES) < COLUMN_FADE_FRAMES) {
        g_MagicColumnWork->scale.vx = COLUMN_WIDTH;
        frame = frame * 0x1000 / COLUMN_FADE_FRAMES;
        g_MagicColumn.color = frame;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->angles, &g_MagicColumnWork->matrix);
    g_MagicColumnWork->matrix.t[0] = effect->pos.vx;
    g_MagicColumnWork->matrix.t[1] = effect->pos.vy;
    g_MagicColumnWork->matrix.t[2] = effect->pos.vz;
    ScaleMatrix(&g_MagicColumnWork->matrix, &g_MagicColumnWork->scale);
    CompMatrix(&g_MagicView, &g_MagicColumnWork->matrix, &g_MagicColumnWork->matrix);
    SetRotMatrix(&g_MagicColumnWork->matrix);
    SetTransMatrix(&g_MagicColumnWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicColumn, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// One a frame, each at least a quarter of the circle further.
void MagicAddColumns(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicGospelEffect* column;
    s32 count;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * 256) & 0xFF) + 256; count >= 256;) {
            count -= 256;
            column = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawColumn)];
            g_MagicColumnAngle += (rand() & 0x7FF) + 1024;
            column->pos.vx = rsin(g_MagicColumnAngle) * 500 >> 12;
            column->pos.vy = -7500;
            column->pos.vz = rcos(g_MagicColumnAngle) * 500 >> 12;
            column->angles.vx = 192;
            column->angles.vy = g_MagicColumnAngle;
            column->angles.vz = 0;
        }
        effect->frame++;
        if (effect->frame >= COLUMNS_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
