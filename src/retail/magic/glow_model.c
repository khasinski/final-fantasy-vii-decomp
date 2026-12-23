//! PSYQ=3.3 CC1=2.6.3

#include "glow_quads.h"
#include "spad_stack.h"

// Draws a model made only of glowing quads.
void* MagicAddGlowModel(GlowWork* work, s32 fade) {
    u8* vertices = work->model + 4;
    s32* faces = (s32*)(vertices + *(s32*)work->model);

    work->header = *faces & 0xFFFF0000;
    SetSpadStack(SPAD_STACK);
    MagicAddGlowQuads(work, vertices, (GlowFaceList*)(faces + 3), fade);
    ResetSpadStack();
    return work->prim;
}
