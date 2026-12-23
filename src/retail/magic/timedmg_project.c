//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

void MagicProjectClamped(SVECTOR* pos, DVECTOR* out) {
    s32 p;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(pos, (u_long*)out, &p, &flag);

    if (out->vx < g_MagicMargin) {
        out->vx = g_MagicMargin;
    } else if (out->vx > 319 - g_MagicMargin) {
        out->vx = 319 - g_MagicMargin;
    }

    if (out->vy < g_MagicMargin) {
        out->vy = g_MagicMargin;
    } else if (out->vy > 166 - g_MagicMargin) {
        out->vy = 166 - g_MagicMargin;
    }
}
