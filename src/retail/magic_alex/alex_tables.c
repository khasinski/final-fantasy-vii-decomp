//! PSYQ=3.3 CC1=2.6.3
// Tables of the effect alex between its code, pictures and models.
#include "../magic/effect_data.h"
#include "../magic/effect_tables.h"

MATRIX g_MagicScene = {0};
SVECTOR g_MagicSceneRotation = {0, 0, 0};
ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
TILE g_MagicClearTile = {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 0, 0};
POLY_FT4 g_MagicBgPoly = {
    PRIM_LENGTH(9), 0, 0, 0, PRIM_POLY_FT4 | PRIM_TRANS, 0, 0, 127, 224, 0, 256, 0, 127, 224, TPAGE(2, 1, 0, 256), 0,
    256, 127, 224, 0, 256, 256, 127, 224, 0,
};
