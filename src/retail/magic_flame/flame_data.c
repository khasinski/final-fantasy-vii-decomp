//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect flame, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/flame.h"

MagicStreamWork* g_MagicStreamWork = (MagicStreamWork*)getScratchAddr(0);
SVECTOR g_MagicRightMuzzle = {-300, -400, -1061};
SVECTOR g_MagicLeftMuzzle = {300, -400, -1061};
MagicHandWork* g_MagicHandWork = (MagicHandWork*)getScratchAddr(0);
