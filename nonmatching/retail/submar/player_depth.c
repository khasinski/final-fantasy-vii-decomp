//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"

// NONMATCHING: only the first statements differ; v1 and a0 change places and the order of the loads is
// another one (17 lines differ, same size).
// Draws a dotted line from the sea floor up to the submarine of the player.
void SubDrawPlayerDepth(void) {
    u_long* ot;
    u8* prim;
    u32 z;
    s32 x;
    s32 y;
    s32 depth;
    s32 step;
    s32 xy;
    u32 corner;
    s32 flag;
    s32 otz;
    s32 far;

    prim = g_SubPlayerDepthPrims[g_SubBuffer];
    ot = g_SubOt[g_SubBuffer];
    z = g_SubPlayer.pos.vz;
    z >>= 12;
    gte_mtc2(z, 1);
    gte_mtc2(z, 3);
    gte_mtc2(z, 5);
    y = g_SubPlayer.pos.vy >> 12;
    depth = g_SubMapCells[g_SubPlayer.cell].floorY;
    step = depth % 64;
    if (depth - step < y) {
        step = depth - y;
    }
    x = g_SubPlayer.pos.vx >> 12;
    while (y < depth) {
        gte_mtc2((depth << 16) | (x & 0xFFFF), 0);
        depth -= step;
        step = depth - y;
        if (step > 64) {
            step = 64;
        }
        if (y >= depth) {
            depth = y;
        }
        corner = (depth << 16) | (x & 0xFFFF);
        gte_mtc2(corner, 2);
        gte_mtc2(corner, 4);
        gte_rtpt();
        if (depth != y) {
            u_long* entry;
            s32 color;

            color = ((depth / 4 << 8) & 0xFF00) | 0x4A000000;
            *(u_long*)&((LINE_F3*)prim)->r0 = color;
            color = 0x55555555;
            ((LINE_F3*)prim)->pad = color;
            gte_readflag(flag);
            if (flag >= 0) {
                gte_stline0(prim);
                gte_readsxy1(xy);
                *(u_long*)&((LINE_F3*)prim)->x1 = xy;
                xy = (((u32)xy >> 16) << 16) | (((s16)xy + 2) & 0xFFFF);
                *(u_long*)&((LINE_F3*)prim)->x2 = xy;
                gte_readsz12(otz, far);
                if (otz < far) {
                    far = otz;
                }
                far >>= 2;
                if (far >= SUB_OT_LENGTH) {
                    break;
                }
                entry = &ot[far];
                *(u_long*)prim = SUB_ADDR(*entry) | 0x05000000;
                *entry = SUB_ADDR(prim);
                prim += sizeof(LINE_F3);
            }
        } else {
            u_long* entry;

            *(u_long*)&((LINE_F2*)prim)->r0 = ((depth / 4 << 8) & 0xFF00) | 0x42000000;
            gte_readflag(flag);
            if (flag >= 0) {
                gte_stline01(prim);
                gte_readsz12(otz, far);
                if (otz < far) {
                    far = otz;
                }
                far >>= 2;
                if (far >= SUB_OT_LENGTH) {
                    break;
                }
                entry = &ot[far];
                *(u_long*)prim = SUB_ADDR(*entry) | 0x03000000;
                *entry = SUB_ADDR(prim);
                prim += sizeof(LINE_F2);
            }
        }
    }
}
