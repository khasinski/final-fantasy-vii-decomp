//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SPARK_COUNT 200

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern u_long g_MagicTexture[];

void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x11F, caster, 0x40);
    for (i = 0; i < SPARK_COUNT; i++) {
        g_MagicSparks[i].active = 0;
    }
}
