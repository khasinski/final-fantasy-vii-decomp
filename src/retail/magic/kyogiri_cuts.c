//! PSYQ=3.3 CC1=2.6.3
#include "kyogiri.h"

extern SpriteAnim g_MagicFirstCut;
extern SpriteAnim g_MagicSecondCut;
extern SpriteAnim g_MagicThirdCut;

void MagicUpdateCuts(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicSlashEffect* cut;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 5) {
        cut = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
        cut->frames = &g_MagicFirstCut;
        cut->startFrame = effect->frame;
        cut->pos = effect->pos;
        cut->depth = effect->depth;
    }
    if (effect->frame == 9) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x12);
    }
    if (effect->frame == 15) {
        cut = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
        cut->frames = &g_MagicSecondCut;
        cut->startFrame = effect->frame;
        cut->pos = effect->pos;
        cut->depth = effect->depth;
    }
    if (effect->frame == 19) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x12);
    }
    if (effect->frame == 26) {
        cut = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
        cut->frames = &g_MagicThirdCut;
        cut->startFrame = effect->frame;
        cut->pos = effect->pos;
        cut->depth = effect->depth;
    }
    if (effect->frame == 30) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x1B);
    }
    if (effect->frame == CUT_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x21);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnCuts(s32 target, s32 caster) {
    MagicSlashEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateCuts)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->depth = -g_BattleModels[target].collisionRadius;
}
