//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} SBeamTickEffect;

extern SBeamTickEffect g_BattleEffectSlots[];

void MagicUpdateSBeam(void) {
    SBeamTickEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamTickEffect* child;

    if (!g_BattlePaused) {
        if (slot->frame == 18) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeamHits)];
            child->state = 0;
            BattleAkaoCommand(0x20, 0x40, 0x246);
        }
        if (slot->frame == 90) {
            MagicAnimationRegister(0x3F0, 0, 5, MagicSpawnTargetBeam);
            BattleEffectRegister(MagicSpawnSubBeams);
            slot->state = -1;
        }
        slot->frame++;
    }
}
