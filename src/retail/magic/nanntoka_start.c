//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[12];
    s16 step;
    s16 pad1E;
} MagicSceneEffect;

extern MagicSceneEffect g_BattleEffectSlots[];
extern MagicSceneEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];
extern s32 g_MagicHitTargets;
extern s32 g_MagicCloudsLeft;
extern s32 g_MagicActive;

void MagicSelectPage(void);
void MagicUpdateScene(void);
void MagicUpdateStars(void);
void MagicInitScene(void);
void MagicClearStars(void);

void MagicBegin(void) {
    s32 unused[2];

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateScene)].step = 0;
    BattleEffectRegister(MagicUpdateStars);
    MagicInitScene();
    MagicClearStars();
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBegin);
    g_MagicHitTargets = targets;
    g_MagicActive = g_MagicCloudsLeft = 1;
    BattleAkaoCommand(0x21, 0x40, 0x127, 0x128);
}
