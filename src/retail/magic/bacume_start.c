//! PSYQ=3.3 CC1=2.6.3
#include "bacume.h"

extern u_long g_MagicTexture[];

void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    for (i = 0; i < TRAIL_COUNT; i++) {
        g_MagicTrails[i].active = 0;
    }
    BattlePlaySoundAtActor(0x61, caster, AKAO_PAN_CENTER);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0xC00, 8);
}
