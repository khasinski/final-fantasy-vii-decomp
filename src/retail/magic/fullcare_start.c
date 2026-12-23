//! PSYQ=3.3 CC1=2.6.3
#include "fullcare.h"

extern u16 g_MagicColors[COLORS];
extern u_long g_MagicTexture[];

void MagicClearSparks(void);
void MagicUpdateSparks(void);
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
    MagicClearSparks();
    BattleEffectRegister(MagicUpdateSparks);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x1FE);
}
