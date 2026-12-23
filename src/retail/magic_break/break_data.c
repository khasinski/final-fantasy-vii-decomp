//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect break, after its pictures and models.
#include "../magic/effect_data.h"

extern s32 g_BreakWhirlModel[];
extern s32 g_BreakPillarModel[];
extern s32 g_BreakRingModel[];

SVECTOR g_MagicWhirlRotation = {0, 0, 0};
ModelRenderDesc g_MagicWhirl = {g_BreakWhirlModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicPillar = {g_BreakPillarModel, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicPillarMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
MATRIX g_MagicRingMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicRing = {g_BreakRingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
