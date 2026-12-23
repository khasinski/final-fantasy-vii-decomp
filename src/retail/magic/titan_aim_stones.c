//! PSYQ=3.3 CC1=2.6.3
#include "titan_shards.h"

int rand(void);

extern s32 g_MagicStoneModel[];
extern u8 g_MagicStoneVertices[];
extern MagicShard g_MagicStones[];

#define EDGE_A ((VECTOR*)0x1F800000)
#define TOO_LONG(value) ((u32)((value) + 0x4000) > 0x8000)

extern s32 g_MagicPlateSize;
extern SVECTOR g_MagicPlateVertices[];
extern MagicShard g_MagicPieces[];

// The stones fly off along the normals of their faces.
void MagicAimStones(void) {
    VECTOR* edges = EDGE_A;
    s32* model = g_MagicStoneModel;
    u8* pool = g_MagicStoneVertices;
    ModelFacePtr face;
    MagicShard* stone;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* c;
    u8* faces;
    s32 size;
    s32 count;
    s32 i;

    size = *model / 4 * 4;
    faces = MODEL_POOL(model);
    face.list = (s16*)(size + faces);
    stone = g_MagicStones;
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        stone->pos.vx = stone->pos.vy = stone->pos.vz = 0;
        a = MODEL_VERTEX(pool, face.ft3->v0);
        b = MODEL_VERTEX(pool, face.ft3->v1);
        c = MODEL_VERTEX(pool, face.ft3->v2);
        edges[0].vx = b->vx - a->vx;
        edges[0].vy = b->vy - a->vy;
        edges[0].vz = b->vz - a->vz;
        edges[1].vx = c->vx - b->vx;
        edges[1].vy = c->vy - b->vy;
        edges[1].vz = c->vz - b->vz;
        OuterProduct0(&edges[0], &edges[1], &edges[2]);
        while (TOO_LONG(edges[2].vx) || TOO_LONG(edges[2].vy) || TOO_LONG(edges[2].vz)) {
            edges[2].vx >>= 1;
            edges[2].vy >>= 1;
            edges[2].vz >>= 1;
        }
        VectorNormal(&edges[2], &edges[2]);
        stone->velocity.vx = (u32)(-edges[2].vx * 25) >> 9;
        stone->velocity.vy = (u32)(-edges[2].vy * 25) >> 9;
        stone->velocity.vz = (u32)(-edges[2].vz * 25) >> 9;
        stone->fade = 0;
        stone->rotation.vx = stone->rotation.vy = stone->rotation.vz = 0;
        stone->spin.vx = rand() & 0xFF;
        stone->spin.vy = rand() & 0xFF;
        stone->spin.vz = rand() & 0xFF;
        stone++;
        face.ft3++;
    }
}

// The pieces of the plate fly away from its middle.
void MagicAimPieces(void) {
    s32 size = g_MagicPlateSize;
    MagicShard* piece = g_MagicPieces;
    ModelFacePtr face;
    SVECTOR* corner;
    s32 count;
    s32 i;
    u8* pool = (u8*)g_MagicPlateVertices;

    face.list = (s16*)(pool + size);
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        corner = MODEL_VERTEX(pool, face.ft3->v0);
        piece->pos.vx = piece->pos.vy = piece->pos.vz = 0;
        piece->velocity.vx = corner->vx >> 5;
        piece->velocity.vy = rand() % 190 + 10;
        piece->velocity.vz = corner->vz >> 5;
        piece->rotation.vx = piece->rotation.vy = piece->rotation.vz = 0;
        piece->spin.vx = rand() & 0xFF;
        piece->spin.vy = rand() & 0xFF;
        piece->spin.vz = rand() & 0xFF;
        piece->fade = 0;
        piece++;
        face.ft3++;
    }
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        corner = MODEL_VERTEX(pool, face.ft4->v0);
        piece->pos.vx = piece->pos.vy = piece->pos.vz = 0;
        piece->velocity.vx = corner->vx >> 4;
        piece->velocity.vy = rand() % 190 + 10;
        piece->velocity.vz = corner->vz >> 4;
        piece->rotation.vx = piece->rotation.vy = piece->rotation.vz = 0;
        piece->spin.vx = rand() & 0xFF;
        piece->spin.vy = rand() & 0xFF;
        piece->spin.vz = rand() & 0xFF;
        piece->fade = 0;
        piece++;
        face.ft4++;
    }
}
