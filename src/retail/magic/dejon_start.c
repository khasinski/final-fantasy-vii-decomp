//! PSYQ=3.3 CC1=2.6.3
#include "dejon.h"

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
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x4F);
}
