//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"

extern s32 g_MagicActive; // set, never read

void MagicUpdateScene(void);

void MagicBeginAnimation(void) {
    SVECTOR unused; // the original reserves this space

    CURRENT_EFFECT->scene.startFrame = EFFECT_DONE;
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateScene)].scene.step = SCENE_WIPE;
    BattleEffectRegister(MagicUpdateStars);
    MagicInitPieces();
    MagicClearStars();
}

void MagicStart(s32 targets, s32 caster) {
    START_PAGE_TASK();
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicHitTargets = targets;
    g_MagicActive = g_MagicBreakPending = 1;
    BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, AKAO_PAN_CENTER, 0x127, 0x128);
}
