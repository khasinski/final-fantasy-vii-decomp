//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicTargetMask;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];
extern u16 g_MagicPalettes[15][16];

void MagicUpdateAttack(void);

// Makes fifteen copies of the palette of the texture, each turned by one more colour.
void MagicStart(s32 targets, s32 caster) {
    u16* source;
    s32 color;
    s32 i;
    s32 j;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargetMask = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    source = (u16*)g_MagicTexture + 11;
    for (i = 0; i < 15; i++) {
        color = *source++;
        g_MagicPalettes[i][0] = 0;
        for (j = 0; j < 15; j++) {
            g_MagicPalettes[j][(j + i) % 15 + 1] = color;
        }
    }
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicUpdateAttack);
    BattleAkaoCommand(0x20, 0x40, 0x4F);
}
