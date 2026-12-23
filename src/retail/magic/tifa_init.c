//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern u_long g_MagicTexture[];
extern u8* g_MagicPrimBase; // the pages of primitives lie behind the textures
extern RECT g_MagicClutRect;
extern u32 g_MagicClutData[];

void BattleEnqueueLoadImage(RECT* rect, u32* data);
void MagicBuildCircle(s32 count, s32 radius);
void MagicBuildCircleTo(s32 count, s32 radius, SVECTOR* out);

void MagicStart(void) {
    u_long* tex = g_MagicTexture;

    g_MagicPrimBase = (u8*)tex;
    g_MagicTexEnd = tex + 0x2400;
    BattleSetLoadTimToVram(tex, 0, 0, 0);
    BattleEnqueueLoadImage(&g_MagicClutRect, g_MagicClutData);
    MagicBuildCircle(8, 0x100);
    MagicBuildCircleTo(32, 0x200, g_MagicOuterRing);
    MagicBuildCircleTo(32, 0x180, g_MagicInnerRing);
}
