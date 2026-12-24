//! PSYQ=3.3 CC1=2.6.3
#include "fullcare.h"

extern u16 g_MagicColors[COLORS];

void MagicAttachTarget(s32 target, s32 caster);

// Every palette is the one before it, turned by one colour.
void MagicInitPalettes(void) {
    u16* colors = g_MagicColors;
    s32 i;
    s32 j;

    for (i = 0; i < COLORS; i++) {
        for (j = 0; j < COLORS; j++) {
            g_MagicPalettes[i][j] = colors[(j + i) & 0xF];
        }
    }
}

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicInitPalettes();
    BattleEffectRegister(MagicFlipPage);
    MagicClearParticles();
    BattleEffectRegister(MagicUpdateParticles);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1FE);
}
