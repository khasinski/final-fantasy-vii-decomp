//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

void MagicUpdateRippleGrid(s32 depthScale, s32 phase, s32 amp) {
    s32 ox;
    s32 oy;
    s32 p;
    s32 flag;
    SVECTOR* in = (SVECTOR*)0x1F800000;
    DVECTOR* out = (DVECTOR*)0x1F800008;
    s32 ring;
    s32 seg;
    s32 r;
    s32 angle;
    s32 scale;

    g_MagicGridMat.t[2] = ReadGeomScreen() * 4;
    ReadGeomOffset(&ox, &oy);
    SetRotMatrix(&g_MagicGridMat);
    SetTransMatrix(&g_MagicGridMat);

    for (ring = 0; ring < 16; ring++) {
        r = (ring * g_MagicMargin) / 16;
        for (seg = 0; seg < 16; seg++) {
            angle = seg * 0x100;
            in->vx = (r * rsin(angle)) >> 12;
            in->vy = (r * rcos(angle)) >> 12;
            in->vz = (depthScale * g_MagicGridDepths[ring][seg]) >> 12;
            RotTransPers(in, (u_long*)out, &p, &flag);
            if (amp != 0) {
                out->vx -= ox;
                out->vy -= oy;
                scale = ((rsin(SquareRoot0(out->vx * out->vx + out->vy * out->vy) * 100 + phase) * amp) >> 12) + 0x1000;
                out->vx = ((out->vx * scale) >> 12) + ox;
                out->vy = ((out->vy * scale) >> 12) + oy;
            }
            g_MagicGridPts[ring][seg].vx = out->vx - ox;
            g_MagicGridPts[ring][seg].vy = out->vy - oy;
        }
    }
}
