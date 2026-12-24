//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"
#include "model_prims.h"
#include "model_prims_scatter.h"
#include "effect_data.h"
#include <psxsdk/inline_o.h>
#include <psxsdk/gtemac.h>

// Work area in the scratchpad.
typedef struct {
    SVECTOR v[4]; // corners of the face relative to its centre; the last one is not used
    SVECTOR centre;
} KujataShardFaceWork;

typedef union {
    s16* list;
    MagicShardFace* shard;
} ShardFacePtr;

#define SHARD_WORK ((KujataShardFaceWork*)0x1F800300)
#define SHARD_TRANSFORM ((MATRIX*)(SHARD_WORK + 1))

#define SHARD_CODE (PRIM_POLY_FT3 | PRIM_TRANS)
#define SHARD_LIGHTNING_CLUT PALETTE(0)
#define SHARD_LIGHTNING_TPAGE PAGE(1, 768, 0)
#define SHARD_LIGHTNING_COLOR 0x808080

// Moves the corners of a face so that its centre is the origin.
#define CENTRE_FACE(work, v0, v1, v2)                                                                                  \
    {                                                                                                                  \
        (work)->centre.vx = ((v0)->vx + (v1)->vx + (v2)->vx) / 3;                                                      \
        (work)->centre.vy = ((v0)->vy + (v1)->vy + (v2)->vy) / 3;                                                      \
        (work)->centre.vz = ((v0)->vz + (v1)->vz + (v2)->vz) / 3;                                                      \
        (work)->v[0].vx = (v0)->vx - (work)->centre.vx;                                                                \
        (work)->v[0].vy = (v0)->vy - (work)->centre.vy;                                                                \
        (work)->v[0].vz = (v0)->vz - (work)->centre.vz;                                                                \
        (work)->v[1].vx = (v1)->vx - (work)->centre.vx;                                                                \
        (work)->v[1].vy = (v1)->vy - (work)->centre.vy;                                                                \
        (work)->v[1].vz = (v1)->vz - (work)->centre.vz;                                                                \
        (work)->v[2].vx = (v2)->vx - (work)->centre.vx;                                                                \
        (work)->v[2].vy = (v2)->vy - (work)->centre.vy;                                                                \
        (work)->v[2].vz = (v2)->vz - (work)->centre.vz;                                                                \
    }

// Colours the triangle: rgb fades to the far colour.
#define SET_SHARD_COLOR(poly, rgb, value, fade)                                                                        \
    {                                                                                                                  \
        rgb = value;                                                                                                   \
        gte_ldrgb(&rgb);                                                                                               \
        gte_lddp(fade);                                                                                                \
        gte_dpcs();                                                                                                    \
        gte_strgb(&rgb);                                                                                               \
        PRIM_WORD((poly)->r0) = rgb | (SHARD_CODE << 24);                                                              \
    }

// The texture of the model.
#define SET_SHARD_MODEL_UV(poly, face)                                                                                 \
    {                                                                                                                  \
        PRIM_WORD((poly)->u0) = (face)->uv0;                                                                           \
        PRIM_HALF((poly)->u1) = (face)->uv1;                                                                           \
        PRIM_HALF((poly)->u2) = (face)->uv2;                                                                           \
    }

// The texture of the lightning.
#define SET_SHARD_LIGHTNING_UV(poly, uv)                                                                               \
    {                                                                                                                  \
        PRIM_WORD((poly)->u0) = (uv)->uv0 | (SHARD_LIGHTNING_CLUT << 16);                                              \
        PRIM_HALF((poly)->u1) = (uv)->uv1;                                                                             \
        PRIM_HALF((poly)->u2) = (uv)->uv2;                                                                             \
    }

// Draws the textured triangles of a model as pieces of lightning that fly from the points `from`
// to their places around the points `to` (t from 0 to 0x1000). The lightning fades out by fade, and
// the texture of the model appears.
void* MagicAddGatheringShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* from, SVECTOR* to,
                              KujataShardUv* uv, s16 t, s16 fade, MATRIX* view, MATRIX* local) {
    s32 flag;
    s32 otz;
    s32 rgb;
    s32 i;
    s32 count;
    ShardFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    u16 tpage;
    POLY_FT3* poly;
    KujataShardFaceWork* work;
    MATRIX* transform;

    SetFarColor(0, 0, 0);
    work = SHARD_WORK;
    transform = SHARD_TRANSFORM;
    poly = buffer;
    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*face.list++ & MODEL_TPAGE_MASK);
    v0 = MODEL_VERTEX(pool, face.shard->v0);
    v1 = MODEL_VERTEX(pool, face.shard->v1);
    v2 = MODEL_VERTEX(pool, face.shard->v2);
    for (i = 0; i < count; i++) {
        CENTRE_FACE(work, v0, v1, v2);
        local->t[0] = ((work->centre.vx + to->vx) * t + from->vx * (0x1000 - t)) >> 12;
        local->t[1] = ((work->centre.vy + to->vy) * t + from->vy * (0x1000 - t)) >> 12;
        local->t[2] = ((work->centre.vz + to->vz) * t + from->vz * (0x1000 - t)) >> 12;
        from++;
        to++;
        gte_CompMatrix(view, local, transform);
        gte_SetRotMatrix(transform);
        gte_SetTransMatrix(transform);
        gte_ldv3(&work->v[0], &work->v[1], &work->v[2]);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.shard[1].v0);
        v1 = MODEL_VERTEX(pool, face.shard[1].v1);
        v2 = MODEL_VERTEX(pool, face.shard[1].v2);
        gte_stflg(&flag);
        if (!(flag & GTE_CLIP_FLAGS)) {
            gte_avsz3();
            poly->tag = PRIM_LENGTH(7);
            gte_stotz(&otz);
            addPrim(&ot[otz >> (14 - shift)], poly);
            gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
            poly->tpage = SHARD_LIGHTNING_TPAGE;
            SET_SHARD_COLOR(poly, rgb, SHARD_LIGHTNING_COLOR, fade);
            SET_SHARD_LIGHTNING_UV(poly, uv);
            poly++;
            if (fade != 0) {
                poly->tag = PRIM_LENGTH(7);
                addPrim(&ot[otz >> (14 - shift)], poly);
                gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
                poly->tpage = tpage;
                SET_SHARD_COLOR(poly, rgb, (face.shard->grey << 8) | face.shard->grey | (face.shard->grey << 16),
                                0x1000 - fade);
                SET_SHARD_MODEL_UV(poly, face.shard);
                poly++;
            }
        }
        face.shard++;
        uv++;
    }
    return poly;
}

// Draws the textured triangles of a model as pieces that fly apart: each is moved by its own
// velocity times t. The texture of the model fades out by fade, and that of the lightning appears.
void* MagicAddBurstingShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* velocity,
                             KujataShardUv* uv, s16 t, s16 fade, MATRIX* view, MATRIX* local) {
    s32 flag;
    s32 otz;
    s32 rgb;
    s32 i;
    s32 count;
    ShardFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    u16 tpage;
    POLY_FT3* poly;
    KujataShardFaceWork* work;
    MATRIX* transform;

    SetFarColor(0, 0, 0);
    work = SHARD_WORK;
    transform = SHARD_TRANSFORM;
    poly = buffer;
    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*face.list++ & MODEL_TPAGE_MASK);
    v0 = MODEL_VERTEX(pool, face.shard->v0);
    v1 = MODEL_VERTEX(pool, face.shard->v1);
    v2 = MODEL_VERTEX(pool, face.shard->v2);
    for (i = 0; i < count; i++) {
        CENTRE_FACE(work, v0, v1, v2);
        local->t[0] = work->centre.vx + ((velocity->vx * t) >> 12);
        local->t[1] = work->centre.vy + ((velocity->vy * t) >> 12);
        local->t[2] = work->centre.vz + ((velocity->vz * t) >> 12);
        velocity++;
        gte_CompMatrix(view, local, transform);
        gte_SetRotMatrix(transform);
        gte_SetTransMatrix(transform);
        gte_ldv3(&work->v[0], &work->v[1], &work->v[2]);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.shard[1].v0);
        v1 = MODEL_VERTEX(pool, face.shard[1].v1);
        v2 = MODEL_VERTEX(pool, face.shard[1].v2);
        gte_stflg(&flag);
        if (!(flag & GTE_CLIP_FLAGS)) {
            gte_avsz3();
            poly->tag = PRIM_LENGTH(7);
            gte_stotz(&otz);
            addPrim(&ot[otz >> (14 - shift)], poly);
            gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
            poly->tpage = tpage;
            SET_SHARD_COLOR(poly, rgb, face.shard->grey | (face.shard->grey << 8) | (face.shard->grey << 16), fade);
            SET_SHARD_MODEL_UV(poly, face.shard);
            poly++;
            if (fade != 0) {
                poly->tag = PRIM_LENGTH(7);
                addPrim(&ot[otz >> (14 - shift)], poly);
                gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
                poly->tpage = SHARD_LIGHTNING_TPAGE;
                SET_SHARD_COLOR(poly, rgb, SHARD_LIGHTNING_COLOR, 0x1000 - fade);
                SET_SHARD_LIGHTNING_UV(poly, uv);
                poly++;
            }
        }
        face.shard++;
        uv++;
    }
    return poly;
}

// Like MagicAddBurstingShards, but without the lightning: at every second piece a glint grows with fade.
void* MagicAddGlintingShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* velocity, s16 t,
                             s16 fade, MATRIX* view, MATRIX* local) {
    s32 flag;
    s32 otz;
    s32 rgb;
    s32 i;
    s32 count;
    ShardFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    u16 tpage;
    POLY_FT3* poly;
    KujataShardFaceWork* work;
    MATRIX* transform;

    SetFarColor(0, 0, 0);
    work = SHARD_WORK;
    transform = SHARD_TRANSFORM;
    poly = buffer;
    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*face.list++ & MODEL_TPAGE_MASK);
    v0 = MODEL_VERTEX(pool, face.shard->v0);
    v1 = MODEL_VERTEX(pool, face.shard->v1);
    v2 = MODEL_VERTEX(pool, face.shard->v2);
    for (i = 0; i < count; i++) {
        CENTRE_FACE(work, v0, v1, v2);
        local->t[0] = work->centre.vx + ((velocity->vx * t) >> 12);
        local->t[1] = work->centre.vy + ((velocity->vy * t) >> 12);
        local->t[2] = work->centre.vz + ((velocity->vz * t) >> 12);
        velocity++;
        gte_CompMatrix(view, local, transform);
        gte_SetRotMatrix(transform);
        gte_SetTransMatrix(transform);
        gte_ldv3(&work->v[0], &work->v[1], &work->v[2]);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.shard[1].v0);
        v1 = MODEL_VERTEX(pool, face.shard[1].v1);
        v2 = MODEL_VERTEX(pool, face.shard[1].v2);
        gte_stflg(&flag);
        if (!(flag & GTE_CLIP_FLAGS)) {
            gte_avsz3();
            poly->tag = PRIM_LENGTH(7);
            gte_stotz(&otz);
            addPrim(&ot[otz >> (14 - shift)], poly);
            gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
            poly->tpage = tpage;
            SET_SHARD_COLOR(poly, rgb, face.shard->grey | (face.shard->grey << 8) | (face.shard->grey << 16), fade);
            SET_SHARD_MODEL_UV(poly, face.shard);
            poly++;
            if (fade != 0 && !(i & 1)) {
                transform->m[0][0] = transform->m[1][1] = transform->m[2][2] = fade * 2;
                transform->m[0][1] = transform->m[0][2] = transform->m[1][0] = transform->m[1][2] =
                    transform->m[2][0] = transform->m[2][1] = 0;
                SetRotMatrix(transform);
                poly = BattleSpriteAnimAdd(&g_MagicShardGlint, g_cDb->ot, 12, poly);
            }
        }
        face.shard++;
    }
    return poly;
}

// Draws a sprite at every second triangle of a model, on its way from the origin (t = 0) to
// its place around the point of `to`.
// The original passes `ot` and `shift`, but the function does not use them.
void* MagicAddGatheringGlints(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* to, s16 t,
                              MATRIX* view, MATRIX* local, SpriteRenderDesc* sprite) {
    s32 i;
    s32 count;
    ShardFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    KujataShardFaceWork* work = SHARD_WORK;
    MATRIX* transform = SHARD_TRANSFORM;

    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i += 2) {
        v0 = MODEL_VERTEX(pool, face.shard->v0);
        v1 = MODEL_VERTEX(pool, face.shard->v1);
        v2 = MODEL_VERTEX(pool, face.shard->v2);
        CENTRE_FACE(work, v0, v1, v2);
        local->t[0] = ((work->centre.vx + to->vx) * t) >> 12;
        local->t[1] = ((work->centre.vy + to->vy) * t) >> 12;
        local->t[2] = ((work->centre.vz + to->vz) * t) >> 12;
        to += 2;
        gte_CompMatrix(view, local, transform);
        transform->m[0][0] = transform->m[1][1] = transform->m[2][2] = 0x2000;
        transform->m[0][1] = transform->m[0][2] = transform->m[1][0] = transform->m[1][2] = transform->m[2][0] =
            transform->m[2][1] = 0;
        gte_SetRotMatrix(transform);
        gte_SetTransMatrix(transform);
        face.shard++;
        face.shard++; // skip one
        buffer = BattleSpriteAnimAdd(sprite, g_cDb->ot, 12, buffer);
    }
    return buffer;
}
