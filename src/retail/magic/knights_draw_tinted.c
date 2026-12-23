//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

void* MagicKnightsDrawTinted(
    ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim, CVECTOR* farColor, s32 fade
) {
    CVECTOR col;

    SetFarColor(0, 0, 0);
    DpqColor(farColor, fade, &col);
    desc->color += ((0x1000 - desc->color) * fade) >> 12;
    SetFarColor(col.r, col.g, col.b);
    return BattleModelAddPrims(desc, ot, shift, prim);
}
