//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

void MagicDrawAlexSmoke(SVECTOR* pos, s32 frame, s16 scale) {
    MagicSetBillboardAt(pos, scale, 0);
    g_MagicSmokeDesc.frame = frame;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDesc, g_cDb->ot, 12, g_BattlePrim);
}
