//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"
#include "page_task.h"

extern u_long g_MagicTexture[];
extern s32 g_MagicActive;

void MagicUpdateScene(void);

void MagicBeginAnimation(void) {
    SVECTOR unused; // the original reserves this space

    g_BattleEffectSlots[g_BattleEffectCursor].scene.startFrame = EFFECT_DONE;
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateScene)].scene.step = 0;
    BattleEffectRegister(MagicUpdateStars);
    MagicInitPieces();
    MagicClearStars();
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicHitTargets = targets;
    g_MagicActive = g_MagicCloudsLeft = 1;
    BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, AKAO_PAN_CENTER, 0x127, 0x128);
}
