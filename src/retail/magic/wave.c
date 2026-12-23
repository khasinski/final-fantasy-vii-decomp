//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad[7];
    s16 sprite;
    s16 pad2[2];
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_MagicTargets;

s32 BattleEffectRegister(void (*callback)(void));
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void BattleQueueTargetImpact(u32 target);
void MagicDrawWave(void);
void MagicDrawSequence(void);

// Darken the stage, roll the wave in and splash every target as it passes.
void MagicUpdateWave(void) {
    MagicWaveEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicWaveEffect* splash;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
            BattleFixedPointRampUpdateInit(4096, 4);
        }
        if (effect->frame == 20) {
            BattleFixedPointRampUpdateInit(0, 8);
        }
        if (effect->frame == 0) {
            BattleEffectRegister(MagicDrawWave);
        }
        if (effect->frame >= 37 && effect->frame < 44) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    splash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSequence)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &splash->pos);
                    splash->pos.vx += rand() % 600 - 300;
                    splash->pos.vy += rand() % 600 - 300;
                    splash->pos.vz += rand() % 600 - 300;
                    splash->sprite = 1;
                    splash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSequence)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &splash->pos);
                    splash->pos.vx += rand() % 1400 - 700;
                    splash->pos.vy += rand() % 1400 - 700;
                    splash->pos.vz += rand() % 1400 - 700;
                    splash->sprite = 0;
                }
            }
        }
        if (effect->frame == 40) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
