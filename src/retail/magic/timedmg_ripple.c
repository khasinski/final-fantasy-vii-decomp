//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad4[14];
} TimeDmgRippleEffect;

extern TimeDmgRippleEffect g_BattleEffectSlots[];

// The screen around the target sinks in, holds, comes back rippling and calms down.
void MagicUpdateRipple(void) {
    TimeDmgRippleEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 step = effect->frame;
    s32 frame = step;
    s32 depth;
    s32 phase;
    s32 amp;

    if (step < 10) {
        depth = step * 150;
        phase = 0;
        amp = 0;
    } else if ((step -= 10) < 5) {
        depth = 1500;
        phase = 0;
        amp = 0;
    } else if ((step -= 5) < 5) {
        depth = -(step * 1500) / 5 + 1500;
        phase = -frame * 0x200;
        amp = step * 0x200 / 5;
    } else if ((step -= 5) < 15) {
        depth = 0;
        phase = -frame * 0x200;
        amp = 0x200;
    } else if ((step -= 15) < 10) {
        depth = 0;
        phase = -frame * 0x200;
        amp = -(step * 0x200) / 10 + 0x200;
    } else {
        effect->state = -1;
        return;
    }
    MagicUpdateRippleGrid(depth, phase, amp);
    MagicDrawRippleMesh(g_MagicScreenPos.vx, g_MagicScreenPos.vy);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
