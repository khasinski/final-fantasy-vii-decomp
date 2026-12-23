//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

#define CHUNK_VERTICES 259
#define CHUNK_SHAPES 10

typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicChunkWork;

extern SVECTOR g_MagicChunkVertices[CHUNK_VERTICES];
extern SVECTOR* g_MagicChunkShapes[CHUNK_SHAPES];
extern MagicChunkWork* g_MagicChunkWork;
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
        if (effect->frame >= 30) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->pos.vy += effect->pos.vz;
            effect->angles.vy += effect->spin;
            effect->startFrame = (effect->startFrame + 1) % CHUNK_SHAPES;
        }
    }
}
