//! PSYQ=3.3 CC1=2.6.3
#include "lamu.h"

void MagicAddDisc(s32 color);

// The discharge of the staff fills the screen.
void MagicDrawDischarge(void) {
    MagicLamuEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;
    s32 size;
    s32 color;
    s32 redBlue;
    s32 green;

    if (frame < 10) {
        color = 0x3200FFFF;
        size = (frame << 11) / 5;
    } else if ((frame -= 10) < 5) {
        size = 0x2000;
        color = frame * -255 / 5 + 255;
        green = color << 8;
        redBlue = color | 0x32000000;
        color = green | redBlue;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)size, 0);
    MagicAddDisc(color);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
