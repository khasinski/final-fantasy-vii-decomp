//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define TRAIL_COUNT 200

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR from;
    SVECTOR to;
} MagicTrail;

extern CVECTOR g_BattleStageFarColor;
extern MagicTrail g_MagicTrails[TRAIL_COUNT];
extern u_long g_MagicTexture[];

void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    for (i = 0; i < TRAIL_COUNT; i++) {
        g_MagicTrails[i].active = 0;
    }
    BattlePlaySoundAtActor(0x61, caster, 0x40);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0xC00, 8);
}
