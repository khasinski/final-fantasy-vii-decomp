//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 used;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicMote;

#define MOTE_COUNT 200

extern MagicMote g_MagicMotes[MOTE_COUNT];
extern u_long g_MagicTexture[];

void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0xB0, caster, 0x40);
    for (i = 0; i < MOTE_COUNT; i++) {
        g_MagicMotes[i].used = 0;
    }
}
