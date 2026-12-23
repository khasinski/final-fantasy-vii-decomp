//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} TimeDmgRippleEffect;

extern TimeDmgRippleEffect g_BattleEffectSlots[];

void MagicTickRipple(void) {
    TimeDmgRippleEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 f = frame;
    s32 depth;
    s32 phase;
    s32 amp;

    if (f < 10) {
        depth = f * 150;
        phase = 0;
        amp = 0;
    } else {
        f -= 10;
        if (f < 5) {
            depth = 1500;
            phase = 0;
            amp = 0;
        } else {
            f -= 5;
            if (f < 5) {
                depth = (-(f * 1500)) / 5 + 1500;
                phase = -frame * 0x200;
                amp = (f * 0x200) / 5;
            } else {
                f -= 5;
                if (f < 15) {
                    depth = 0;
                    phase = -frame * 0x200;
                    amp = 0x200;
                } else {
                    f -= 15;
                    if (f < 10) {
                        depth = 0;
                        phase = -frame * 0x200;
                        amp = (-(f * 0x200)) / 10 + 0x200;
                    } else {
                        slot->state = -1;
                        return;
                    }
                }
            }
        }
    }

    MagicUpdateRippleGrid(depth, phase, amp);
    MagicDrawRippleMesh(g_MagicScreenPos.vx, g_MagicScreenPos.vy);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
