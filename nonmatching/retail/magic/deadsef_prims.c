//! PSYQ=3.3 CC1=2.6.3
#include "model_prims.h"
#include "deadsef.h"
#include <psxsdk/inline_o.h>

#define MODEL_G4_CODE 0x38

extern SVECTOR* g_MagicCorners;

#define ADD_CORNER(out, corner, pos)                                                                                   \
    (out).vx = (corner).vx + (pos)->vx;                                                                                \
    (out).vy = (corner).vy + (pos)->vy;                                                                                \
    (out).vz = (corner).vz + (pos)->vz

// Not matching: the original does not keep the code of the first list in a register.
// Not matching: here "shift" has a register and "14 - shift" is on the stack, in the original it is the other way
// round. The s16 of the first grey level keeps the colour code inside of the loop.
// Draws the faces of a model like BattleModelAddPrims, but every face has its own corners,
// place and brightness. The three lists run on from model to model.
void* MagicAddShardPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MagicShard** shards,
    SVECTOR** places, s16** fades) {
    s32 flag;
    s32 otz;
    u32 rgb;
    s32 i;
    s32 count;
    ModelFacePtr face;
    MagicShard* shard;
    SVECTOR* pos;
    s16* fade;
    SVECTOR* corners;
    u8* pool;
    u16 tpage;
    ModelPrimPtr prim;

    prim.next = buffer;

    shard = *shards;
    pos = *places;
    fade = *fades;
    pool = (u8*)(desc->model + 1);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*(u16*)face.list++ & MODEL_TPAGE_MASK);

    for (i = 0; i < count; i++) {
        corners = g_MagicCorners;
        ADD_CORNER(corners[0], shard->corners[0], pos);
        ADD_CORNER(corners[1], shard->corners[1], pos);
        ADD_CORNER(corners[2], shard->corners[2], pos);
        gte_ldv3(&g_MagicCorners[0], &g_MagicCorners[1], &g_MagicCorners[2]);
        gte_rtpt();
        shard++;
        pos++;
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            gte_avsz3();
            prim.ft3->tag = 7 << 24;
            gte_stotz(&otz);
            addPrim(&ot[otz >> (14 - shift)], prim.next);
            gte_stsxy3(&prim.ft3->x0, &prim.ft3->x1, &prim.ft3->x2);
            PRIM_WORD(prim.ft3->u0) = face.ft3->uv0;
            PRIM_HALF(prim.ft3->u1) = face.ft3->uv1;
            PRIM_HALF(prim.ft3->u2) = face.ft3->uv2;
            prim.ft3->tpage = tpage;
            if (desc->flags & MODEL_DEPTH_CUE) {
                rgb = (s16)face.ft3->grey;
                rgb = MODEL_GREY(MODEL_FT3_CODE, rgb);
                if (*fade != 0) {
                    gte_ldrgb(&rgb);
                    gte_lddp(*fade);
                    gte_dpcs();
                    gte_strgb(&prim.ft3->r0);
                    prim.ft3->code = MODEL_FT3_CODE;
                } else {
                    PRIM_WORD(prim.ft3->r0) = rgb;
                }
            } else {
                // Not set here, unlike below.
                PRIM_WORD(prim.ft3->r0) = MODEL_GREY(MODEL_FT3_CODE, rgb);
            }
            if (desc->flags & MODEL_SEMI_TRANS) {
                prim.ft3->code |= 2;
            }
            prim.ft3++;
        }
        fade++;
        face.ft3++;
    }

    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        corners = g_MagicCorners;
        ADD_CORNER(corners[0], shard->corners[0], pos);
        ADD_CORNER(corners[1], shard->corners[1], pos);
        ADD_CORNER(corners[2], shard->corners[2], pos);
        gte_ldv3(&g_MagicCorners[0], &g_MagicCorners[1], &g_MagicCorners[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            gte_stsxy3(&prim.ft4->x0, &prim.ft4->x1, &prim.ft4->x2);
            corners = g_MagicCorners;
            ADD_CORNER(corners[2], shard->corners[3], pos);
            corners += 2;
            gte_ldv0(corners);
            gte_rtps();
            gte_stsxy(&prim.ft4->x3);
            gte_avsz4();
            gte_stotz(&otz);
            prim.ft4->tag = 9 << 24;
            addPrim(&ot[otz >> (14 - shift)], prim.next);
            PRIM_WORD(prim.ft4->u0) = face.ft4->uv0;
            PRIM_HALF(prim.ft4->u1) = face.ft4->uv1;
            PRIM_HALF(prim.ft4->u2) = face.ft4->uv2;
            PRIM_HALF(prim.ft4->u3) = face.ft4->uv3;
            prim.ft4->tpage = tpage;
            if (desc->flags & MODEL_DEPTH_CUE) {
                u32 grey = face.ft4->grey;
                rgb = MODEL_GREY(MODEL_FT4_CODE, grey);
                if (*fade != 0) {
                    gte_ldrgb(&rgb);
                    gte_lddp(*fade);
                    gte_dpcs();
                    gte_strgb(&prim.ft4->r0);
                    prim.ft4->code = MODEL_FT4_CODE;
                } else {
                    PRIM_WORD(prim.ft4->r0) = rgb;
                }
            } else {
                rgb = (u8)desc->color;
                PRIM_WORD(prim.ft4->r0) = MODEL_GREY(MODEL_FT4_CODE, rgb);
            }
            if (desc->flags & MODEL_SEMI_TRANS) {
                prim.ft4->code |= 2;
            }
            prim.ft4++;
        }
        shard++;
        pos++;
        fade++;
        face.ft4++;
    }

    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        corners = g_MagicCorners;
        ADD_CORNER(corners[0], shard->corners[0], pos);
        ADD_CORNER(corners[1], shard->corners[1], pos);
        ADD_CORNER(corners[2], shard->corners[2], pos);
        gte_ldv3(&g_MagicCorners[0], &g_MagicCorners[1], &g_MagicCorners[2]);
        gte_rtpt();
        shard++;
        pos++;
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            gte_avsz3();
            prim.g3->tag = 6 << 24;
            gte_stotz(&otz);
            addPrim(&ot[otz >> (14 - shift)], prim.next);
            gte_stsxy3(&prim.g3->x0, &prim.g3->x1, &prim.g3->x2);
            if (*fade != 0) {
                gte_ldrgb3(&face.g3->rgb0, &face.g3->rgb1, &face.g3->rgb2);
                gte_lddp(*fade);
                gte_dpct();
                gte_strgb3(&prim.g3->r0, &prim.g3->r1, &prim.g3->r2);
                prim.g3->code = MODEL_G3_CODE;
            } else {
                PRIM_WORD(prim.g3->r0) = face.g3->rgb0;
                PRIM_WORD(prim.g3->r1) = face.g3->rgb1;
                PRIM_WORD(prim.g3->r2) = face.g3->rgb2;
            }
            if (desc->flags & MODEL_SEMI_TRANS) {
                prim.g3->code |= 2;
            }
            prim.g3++;
        }
        fade++;
        face.g3++;
    }

    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        corners = g_MagicCorners;
        ADD_CORNER(corners[0], shard->corners[0], pos);
        ADD_CORNER(corners[1], shard->corners[1], pos);
        ADD_CORNER(corners[2], shard->corners[2], pos);
        gte_ldv3(&g_MagicCorners[0], &g_MagicCorners[1], &g_MagicCorners[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            gte_stsxy3(&prim.g4->x0, &prim.g4->x1, &prim.g4->x2);
            corners = g_MagicCorners;
            ADD_CORNER(corners[2], shard->corners[3], pos);
            corners += 2;
            gte_ldv0(corners);
            gte_rtps();
            gte_stsxy(&prim.g4->x3);
            gte_avsz4();
            gte_stotz(&otz);
            prim.g4->tag = 8 << 24;
            addPrim(&ot[otz >> (14 - shift)], prim.next);
            if (*fade != 0) {
                gte_ldrgb3(&face.g4->rgb0, &face.g4->rgb1, &face.g4->rgb2);
                gte_lddp(*fade);
                gte_dpct();
                gte_strgb3(&prim.g4->r0, &prim.g4->r1, &prim.g4->r2);
                gte_ldrgb(&face.g4->rgb3);
                gte_lddp(*fade);
                gte_dpcs();
                gte_strgb(&prim.g4->r3);
                prim.g4->code = MODEL_G4_CODE;
            } else {
                PRIM_WORD(prim.g4->r0) = face.g4->rgb0;
                PRIM_WORD(prim.g4->r1) = face.g4->rgb1;
                PRIM_WORD(prim.g4->r2) = face.g4->rgb2;
                PRIM_WORD(prim.g4->r3) = face.g4->rgb3;
            }
            if (desc->flags & MODEL_SEMI_TRANS) {
                prim.g4->code |= 2;
            }
            prim.g4++;
        }
        shard++;
        pos++;
        fade++;
        face.g4++;
    }
    *shards = shard;
    *places = pos;
    *fades = fade;
    return prim.next;
}

