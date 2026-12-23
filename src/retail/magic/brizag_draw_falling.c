//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include "spad_stack.h"

void* MagicAddFallingFaces(MagicIceWork* work, u8* vertices, s32* list, s32 frame);

void* MagicAddFalling(MagicIceWork* work, s32 frame) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    s32* list = (s32*)(vertices + *model);

    work->tpage = *list & 0xFFFF0000;
    work->shard = 0;
    SetSpadStack(SPAD_STACK);
    MagicAddFallingFaces(work, vertices, list + 2, frame);
    ResetSpadStack();
    return work->prim;
}
