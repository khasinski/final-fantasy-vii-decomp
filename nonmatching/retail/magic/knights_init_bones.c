//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsBoneDef {
    s16 parent;
    s16 length;
    u32 meshOffset;
} KnightsBoneDef;

typedef struct KnightsSkeletonHeader {
    s16 boneCount;
    s16 pad02;
    KnightsBoneDef bones[1];
} KnightsSkeletonHeader;

typedef struct KnightsBoneNode {
    u8 pad00[0x28];
    s16 rotX;
    s16 rotY;
    s16 length;
    s16 pad2E;
    void* parentMat;
} KnightsBoneNode;

typedef struct KnightsModelWork {
    u8 pad00[0x40];
    KnightsBoneNode nodes[50];
    u8 padA68[0x08];
    s16 lengths[50];
    void* meshes[50];
    u8 padB9C[0x08];
    s16 count;
} KnightsModelWork;

void MagicKnightsInitBones(KnightsSkeletonHeader* header, KnightsModelWork* work) {
    KnightsBoneDef* bone = header->bones;
    s32 i;
    s32 count;
    u32 offset;

    count = work->count = header->boneCount + 1;
    for (i = 0; i < count; i++) {
        work->nodes[i].rotY = 0;
        work->nodes[i].rotX = 0;
        work->nodes[i].parentMat = &work->nodes[bone[i].parent];
        work->nodes[i].length = work->lengths[bone[i].parent];
        work->lengths[i] = bone[i].length;
        offset = bone[i].meshOffset & 0x7FFFFFFF;
        if (offset != 0) {
            work->meshes[i] = (u8*)header + offset;
        } else {
            work->meshes[i] = NULL;
        }
    }
}
