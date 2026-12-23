//! PSYQ=3.3 CC1=2.6.3

#include "wrap_cylinder.h"

void* MagicWrapPillar(WrapWork* work) {
    u8* vertices = work->model + 4;
    s32* faces = (s32*)(vertices + *(s32*)work->model);

    work->header = *faces & 0xFFFF0000;
    SetSpadStack(SPAD_STACK);
    MagicWrapFaces(work, vertices, (WrapFaceList*)(faces + 1));
    ResetSpadStack();
    return work->prim;
}
