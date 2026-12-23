//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

// The deepest place of the sea.
#define SUB_SEA_DEPTH 1024

// Draws a line from the sea floor up to every enemy that the sonar has found. The Japanese version starts
// at the greatest depth, whatever the floor is, and has one colour for all states of the lock.
void SubDrawDepthLines(void) {
    SubEnemy* enemy;
    u_long* ot;
    u8* prim;
    u32 x;
    u32 z;
    u32 y;
    u32 depth;
    u32 color;
    s32 xy;
    u32 corner;
    s32 flag;
    s32 otz;
    s32 far;

    enemy = g_SubEnemies;
    ot = g_SubOt[g_SubBuffer];
    prim = g_SubDepthPrims[g_SubBuffer];
    do {
        if ((enemy->flags & SUB_ENEMY_PRESENT) && (enemy->flags & SUB_ENEMY_SEEN) &&
            (enemy->lockState & SUB_LOCK_MASK)) {
            y = enemy->pos.vy >> 12;
            z = enemy->pos.vz;
            z >>= 12;
#ifdef RETAIL_JP
            depth = SUB_SEA_DEPTH;
#else
            depth = g_SubMapCells[enemy->cell].floorY;
#endif
            gte_mtc2(z, 1);
            gte_mtc2(z, 3);
            gte_mtc2(z, 5);
            x = enemy->pos.vx >> 12;
            while (y < depth) {
                gte_mtc2((depth << 16) | (x & 0xFFFF), 0);
                depth -= 64;
                if (y >= depth) {
                    depth = y;
                }
                corner = (depth << 16) | (x & 0xFFFF);
                gte_mtc2(corner, 2);
                gte_mtc2(corner, 4);
                gte_rtpt();
#ifndef RETAIL_JP
                color = (depth >> 2) & 0xFF;
                if (enemy->fwdDot <= 0) {
                    color = ((color >> 1) + (color >> 2)) << 16;
                } else {
                    switch (enemy->lockState) {
                        case SUB_LOCK_ON:
                            color = (color >> 1) + (color >> 2);
                            break;
                        case SUB_LOCK_READY:
                            color = (color >> 1) | ((color >> 1) << 8);
                            break;
                        case SUB_LOCK_SEEN:
                            color = (color >> 2) | ((color >> 2) << 8);
                            break;
                        case SUB_LOCK_FOUND:
                            color = (color >> 1) << 8;
                            break;
                    }
                }
#endif
                if (depth != y) {
#ifdef RETAIL_JP
                    u32 shade = (((depth >> 2) & 0xFF) << 16) | 0x4A000000;
                    *(u_long*)&((LINE_F3*)prim)->r0 = shade;
                    shade = 0x55555555;
                    ((LINE_F3*)prim)->pad = shade;
#else
                    color |= 0x4A000000;
                    *(u_long*)&((LINE_F3*)prim)->r0 = color;
                    color = 0x55555555;
                    ((LINE_F3*)prim)->pad = color;
#endif
                } else {
#ifdef RETAIL_JP
                    u32 shade = ((depth >> 2) & 0xFF) << 16;

                    shade |= 0x42000000;
                    *(u_long*)&((LINE_F2*)prim)->r0 = shade;
#else
                    color |= 0x42000000;
                    *(u_long*)&((LINE_F2*)prim)->r0 = color;
#endif
                }
                gte_readflg(flag);
                if (flag >= 0) {
                    if (depth != y) {
                        u_long* entry;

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
                    } else {
                        u_long* entry;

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
        enemy++;
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);
}
