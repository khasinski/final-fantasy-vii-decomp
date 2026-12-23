//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The palettes of a model while a summon starts.
#include "battle/battle_private.h"
#include <libetc.h>
#include <psxsdk/inline_c.h>

void BattleSummonTick(void);

// Blends the palettes of a model towards its tint; colour 0 of each is transparent.
void BattleTintModelClut(u8 actor) {
    ClutTintScratch* scratch = (ClutTintScratch*)getScratchAddr(8);
    s16 i;
    s16 j;
    u16 color;

    SetFarColor(g_BattleModels[actor].colorR, g_BattleModels[actor].colorG, g_BattleModels[actor].colorB);
    scratch->depth = g_BattleModels[actor].blendAlpha;
    for (i = 0; i < 3; i++) {
        for (j = 1; j < 16; j++) {
            color = g_BattleUnitCluts[actor].colors[i][j];
            scratch->semiTransBit = 0x8000;
            scratch->in.b = (color & 0x7C00) >> 7;
            scratch->in.g = (color & 0x3E0) >> 2;
            scratch->in.r = (color & 0x1F) << 3;
            gte_ldrgb(&scratch->in);
            gte_lddp(scratch->depth);
            gte_dpcs();
            gte_strgb(&scratch->out);
            scratch->out.b >>= 3;
            scratch->out.g >>= 3;
            scratch->out.r >>= 3;
            g_BattleTintedCluts[actor][i][j] =
                scratch->semiTransBit + (scratch->out.b << 10) + (scratch->out.g << 5) + scratch->out.r;
        }
    }
}

void BattleStartSummon(void) { BattleEffectRegister(BattleSummonTick); }
