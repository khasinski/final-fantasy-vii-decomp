//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} MagicCureEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define COLORS 16

extern MagicCureEffect g_BattleEffectSlots[];
extern u8 g_MagicPages[2][0x10000];
extern u16 g_MagicColors[COLORS];
extern u16 g_MagicPalettes[COLORS][COLORS];
extern u_long g_MagicTexture[];

void MagicClearSparks(void);
void MagicUpdateSparks(void);
void MagicAttachTarget(s32 target, s32 caster);

// The effect flips the pages itself: its frame is the page in use.
void MagicSwapPages(void) {
    MagicCureEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
    }
}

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
    BattleEffectRegister(MagicSwapPages);
    MagicClearSparks();
    BattleEffectRegister(MagicUpdateSparks);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x1FE);
}
