//! PSYQ=3.3 CC1=2.6.3
// Tables of the effect gaisei between its code, pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has gaisei_tables_jp.c
#include "../magic/effect_data.h"

ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicStageAngles = {0x400, 0, 0};
VECTOR g_MagicStageScale = {0xC00, 0x1000, 0x1000};
#endif
