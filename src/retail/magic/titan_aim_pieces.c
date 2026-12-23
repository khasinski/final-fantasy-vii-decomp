//! PSYQ=3.3 CC1=2.6.3
#include "titan_shards.h"

int rand(void);

extern s32 g_MagicPlateSize;
extern u8 g_MagicPlateVertices[];
extern MagicShard g_MagicPieces[];

// The pieces of the plate fly away from its middle.
void MagicAimPieces(void) {
    s32 size = g_MagicPlateSize;
    MagicShard* piece = g_MagicPieces;
    ModelFacePtr face;
    SVECTOR* corner;
    s32 count;
    s32 i;
    u8* pool = g_MagicPlateVertices;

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
