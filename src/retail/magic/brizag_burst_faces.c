//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include <psxsdk/inline_c.h>

// A face that flies off along its normal.
typedef struct {
    s16 offset[3];
    s16 pad6;
    s16 velocity[3];
    s16 padE;
    s16 drag[3];
    s16 pad16;
} MagicShard;

extern MagicShard g_MagicShards[];

// Fades from the seventh frame on.
void* MagicAddBurstFaces(MagicIceWork* work, u8* vertices, s32* list, s32 frame) {
    s32 shift = 14 - work->otLen;
    s32 shard = work->shard;
    s32 count = *list;
    s32 fade;
    MagicIceFace* face;
    POLY_G3* prim;
    s32 x;
    s32 y;
    s32 z;
    s32 i;

    if (frame < 7) {
        fade = 0;
    } else {
        fade = (frame - 6) << 9;
    }
    face = (MagicIceFace*)(list + 1);
    prim = work->prim;
    for (i = 0; i < count; i++, shard++, face++) {
        work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
        work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
        work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
        x = g_MagicShards[shard].offset[0];
        y = g_MagicShards[shard].offset[1];
        z = g_MagicShards[shard].offset[2];
        if (!g_BattlePaused) {
            g_MagicShards[shard].offset[0] += g_MagicShards[shard].velocity[0];
            g_MagicShards[shard].offset[1] += g_MagicShards[shard].velocity[1];
            g_MagicShards[shard].offset[2] += g_MagicShards[shard].velocity[2];
            g_MagicShards[shard].velocity[0] -= g_MagicShards[shard].drag[0];
            g_MagicShards[shard].velocity[1] -= g_MagicShards[shard].drag[1];
            g_MagicShards[shard].velocity[2] -= g_MagicShards[shard].drag[2];
        }
        work->vertices[0].vx += x;
        work->vertices[0].vy += y;
        work->vertices[0].vz += z;
        work->vertices[1].vx += x;
        work->vertices[1].vy += y;
        work->vertices[1].vz += z;
        work->vertices[2].vx += x;
        work->vertices[2].vy += y;
        work->vertices[2].vz += z;
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_avsz3();
            gte_stotz(&work->otz);
            gte_ldrgb3(&face->colors[0], &face->colors[1], &face->colors[2]);
            gte_lddp(fade);
            gte_dpct();
            gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
            setlen(prim, 6);
            setcode(prim, 0x32);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->shard = shard;
    work->prim = prim;
    return face;
}
