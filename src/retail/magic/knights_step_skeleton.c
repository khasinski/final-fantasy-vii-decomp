//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

s32 BattleModelReadAnimStream(void* bones, s32 cursor, s32 count, s32 animData);

void MagicStepKnightSkeleton(KnightSkeleton* skel) {
    if (skel->animCursor != -1) {
        skel->animCursor = BattleModelReadAnimStream(skel->bones, skel->animCursor, skel->boneCount, skel->animData);
        if (skel->animCursor == 0) {
            skel->animCursor = -1;
        }
    }
}
