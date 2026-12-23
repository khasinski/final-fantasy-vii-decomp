//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

typedef struct {
    s16 parent;
    s16 length;
    u32 modelOffset;
} KnightBoneInit;

typedef struct {
    s16 count;
    s16 pad02;
    KnightBoneInit bones[1];
} KnightSkeletonInit;

s32 BattleModelReadAnimStream(void* bones, s32 cursor, s32 count, s32 animData);

void MagicStepKnightSkeleton(KnightSkeleton* skel) {
    if (skel->animCursor != -1) {
        skel->animCursor = BattleModelReadAnimStream(skel->bones, skel->animCursor, skel->boneCount, skel->animData);
        if (skel->animCursor == 0) {
            skel->animCursor = -1;
        }
    }
}

void MagicInitKnightSkeleton(KnightSkeletonInit* init, KnightSkeleton* skel) {
    s32 i;
    s32 count = init->count + 1;
    KnightBoneInit* src = init->bones;
    u32 off;

    skel->boneCount = count;
    for (i = 0; i < count; i++, src++) {
        skel->bones[i].rotY = 0;
        skel->bones[i].rotX = 0;
        skel->bones[i].parent = &skel->bones[src->parent];
        skel->bones[i].parentLen = skel->boneLens[src->parent];
        skel->boneLens[i] = src->length;
        off = src->modelOffset & 0x7FFFFFFF;
        if (off != 0) {
            skel->boneModels[i] = (u8*)init + off;
        } else {
            skel->boneModels[i] = NULL;
        }
    }
}
