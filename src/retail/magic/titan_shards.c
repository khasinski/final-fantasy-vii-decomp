//! PSYQ=3.3 CC1=2.6.3

#include "titan_shards.h"

extern VECTOR g_MagicShardScale;

// Draws the triangles of a model, each at its shard.
void* MagicAddBouncingShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* view,
                              MagicShard* shard) {
    s32 flag;
    s32 otz;
    s32 rgb;
    SVECTOR* vertices = SHARD_VERTICES;
    MATRIX* matrix = SHARD_MATRIX;
    SVECTOR** corners = SHARD_CORNERS;
    u8* pool;
    ModelFacePtr face;
    POLY_FT3* prim;
    s32 i;
    s32 j;
    s32 count;
    u16 tpage;

    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*(u16*)face.list++ & MODEL_TPAGE_MASK);
    corners[0] = MODEL_VERTEX(pool, face.ft3->v0);
    corners[1] = MODEL_VERTEX(pool, face.ft3->v1);
    corners[2] = MODEL_VERTEX(pool, face.ft3->v2);
    prim = buffer;
    for (i = 0; i < count; i++) {
        vertices[4].vx = (corners[0]->vx + corners[1]->vx + corners[2]->vx) / 3;
        vertices[4].vy = (corners[0]->vy + corners[1]->vy + corners[2]->vy) / 3;
        vertices[4].vz = (corners[0]->vz + corners[1]->vz + corners[2]->vz) / 3;
        for (j = 0; j < 3; j++) {
            vertices[j].vx = corners[j]->vx - vertices[4].vx;
            vertices[j].vy = corners[j]->vy - vertices[4].vy;
            vertices[j].vz = corners[j]->vz - vertices[4].vz;
        }
        RotMatrixYXZ(&shard->rotation, matrix);
        matrix->t[0] = vertices[4].vx + shard->pos.vx;
        matrix->t[1] = vertices[4].vy + shard->pos.vy;
        matrix->t[2] = vertices[4].vz + shard->pos.vz;
        if (matrix->t[1] > 0) {
            shard->velocity.vx = 0;
            shard->velocity.vy = 0;
            matrix->t[1] = 0;
        }
        ScaleMatrix(matrix, &g_MagicShardScale);
        gte_CompMatrix(view, matrix, matrix);
        gte_SetRotMatrix(matrix);
        gte_SetTransMatrix(matrix);
        gte_ldv3(&vertices[0], &vertices[1], &vertices[2]);
        gte_rtpt();
        corners[0] = MODEL_VERTEX(pool, face.ft3[1].v0);
        corners[1] = MODEL_VERTEX(pool, face.ft3[1].v1);
        corners[2] = MODEL_VERTEX(pool, face.ft3[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS) && shard->fade < SHARD_FADE_END) {
            gte_avsz3();
            prim->tag = 7 << 24;
            gte_stotz(&otz);
            addPrim(&ot[otz >> (14 - shift)], prim);
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            PRIM_WORD(prim->u0) = face.ft3->uv0;
            PRIM_HALF(prim->u1) = face.ft3->uv1;
            PRIM_HALF(prim->u2) = face.ft3->uv2;
            prim->tpage = tpage;
            rgb = *(s16*)&face.ft3->grey;
            rgb = MODEL_GREY(0, rgb);
            if (shard->fade < SHARD_FADE_START) {
                PRIM_WORD(prim->r0) = rgb | (MODEL_FT3_CODE << 24);
            } else {
                gte_ldrgb(&rgb);
                gte_lddp(shard->fade);
                gte_dpcs();
                gte_strgb(&prim->r0);
                setcode(prim, MODEL_FT3_CODE | 2);
            }
            prim++;
        }
        shard++;
        face.ft3++;
    }
    return prim;
}
