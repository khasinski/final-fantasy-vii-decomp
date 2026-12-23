//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include "spad_stack.h"

void* MagicAddBurstFaces(MagicIceWork* work, u8* vertices, s32* list, s32 frame);

void* MagicAddBurst(MagicIceWork* work, s32 frame) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    s32* list = (s32*)(vertices + *model);

    work->tpage = *list & 0xFFFF0000;
    work->shard = 0;
    work->matrix.m[0][0] = work->matrix.m[1][1] = work->matrix.m[2][2] = work->scale.vx;
    work->matrix.m[0][1] = work->matrix.m[0][2] = work->matrix.m[1][0] = work->matrix.m[1][2] = work->matrix.m[2][0] =
        work->matrix.m[2][1] = 0;
    work->matrix.t[0] = work->pos.vx;
    work->matrix.t[1] = work->pos.vy;
    work->matrix.t[2] = work->pos.vz;
    CompMatrix(&work->view, &work->matrix, &work->matrix);
    SetRotMatrix(&work->matrix);
    SetTransMatrix(&work->matrix);
    SetSpadStack(SPAD_STACK);
    MagicAddBurstFaces(work, vertices, list + 2, frame);
    ResetSpadStack();
    list = work->prim;
    return list;
}
