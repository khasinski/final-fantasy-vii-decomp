//! PSYQ=3.3 CC1=2.6.3
// brizag2 0x30d0. Registers differ.
#include "effect.h"

extern BattleSpriteDesc g_MagicFlareSprites[];
extern s32 g_MagicFlareParts[30];

// A row of sprites on the line between two points, as in a lens.
void MagicAddFlare(SVECTOR* from, SVECTOR* to, u8 level) {
    SVECTOR pos;
    VECTOR delta;
    SVECTOR unused;
    s32 length;
    s32 place;
    s32 i;

    delta.vx = to->vx - from->vx;
    delta.vy = to->vy - from->vy;
    delta.vz = to->vz - from->vz;
    length = SquareRoot0(VectorNormal(&delta, &delta));
    for (i = 0; i < 30; i += 3) {
        place = (length * g_MagicFlareParts[i + 1]) >> 12;
        pos.vx = from->vx + ((place * delta.vx) >> 12);
        pos.vy = from->vy + ((place * delta.vy) >> 12);
        pos.vz = from->vz + ((place * delta.vz) >> 12);
        g_MagicFlareSprites[g_MagicFlareParts[i]].r = g_MagicFlareSprites[g_MagicFlareParts[i]].g =
            g_MagicFlareSprites[g_MagicFlareParts[i]].b = level;
        BattleSetBillboardMatrix(&pos, (s16)g_MagicFlareParts[i + 2], -(g_MagicFlareParts[i + 2] >> 4));
        g_MagicPrimBuffer =
            BattleEffectSpriteAdd(&g_MagicFlareSprites[g_MagicFlareParts[i]], g_cDb->ot, 12, g_MagicPrimBuffer);
    }
}
