//! PSYQ=3.3 CC1=2.6.3
// Settings of the effect siva.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has siva_data_jp.c
#include "../magic/effect_data.h"

typedef struct RotationWork RotationWork;

SVECTOR g_MagicHandOffset = {0, 0, -500};
RotationWork* g_MagicHandWork = (RotationWork*)getScratchAddr(0);
SVECTOR g_MagicSummonOffset = {0, -3000, 0};
SVECTOR* g_MagicSummonWork = (SVECTOR*)getScratchAddr(0);
#endif
