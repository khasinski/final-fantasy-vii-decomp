//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

// Draws a frame around every enemy that the sonar has found. Its colour shows the state of the lock.
void SubDrawMarkers(void) {
    SubEnemy* enemy;
    LINE_F3* prim;
    LINE_F3* last;
    u32 state;
    s32 xy;
    s32 color;
    s32 flag;
    s16 x;
    s16 y;
#ifndef RETAIL_JP
    s32 dist;
#endif
    s16 size;

    enemy = g_SubEnemies;
    last = prim = g_SubMarkerPrims[g_SubBuffer];
    do {
        state = enemy->lockState;
        if (state != 0) {
            xy = ((enemy->pos.vx >> 12) & 0xFFFF) | ((enemy->pos.vy >> 12) << 16);
            gte_mtc2(xy, 0);
            color = (enemy->pos.vz >> 12) & 0xFFFF;
            gte_mtc2(color, 1);
            gte_rtps_nop();
#ifdef RETAIL_JP
            color = SUB_CODE_LINE_F3;
            switch (state) {
                case SUB_LOCK_ON:
                    color = SUB_CODE_LINE_F3 | 0x0000FF;
                    break;
                case SUB_LOCK_READY:
                    color = SUB_CODE_LINE_F3 | 0x00C0C0;
                    break;
                case SUB_LOCK_SEEN:
                    color = SUB_CODE_LINE_F3 | 0x004040;
                    break;
                case SUB_LOCK_FOUND:
                    color = SUB_CODE_LINE_F3 | 0x00FF00;
                    break;
                case 0:
                    break;
            }
#else
            switch (state) {
                case SUB_LOCK_ON:
                    color = 0x0000C0;
                    break;
                case SUB_LOCK_READY:
                    color = 0x008080;
                    break;
                case SUB_LOCK_SEEN:
                    color = 0x004040;
                    break;
                case SUB_LOCK_FOUND:
                    color = 0x008000;
                    break;
            }
            if (enemy->fwdDot <= 0) {
                color = 0xC00000;
            }
            color |= SUB_CODE_LINE_F3;
#endif
            *(u_long*)&prim[0].r0 = color;
#ifdef RETAIL_JP
            prim[0].pad = SUB_LINE_END;
            *(u_long*)&prim[1].r0 = color;
#else
            *(u_long*)&prim[1].r0 = color;
            prim[0].pad = SUB_LINE_END;
#endif
            *(u_long*)&prim[1].pad = SUB_LINE_END;
            gte_readflg(flag);
            if (flag >= 0) {
                gte_readsxy2(xy);
                x = (xy << 16) >> 16;
                y = xy >> 16;
#ifdef RETAIL_JP
                size = 8;
#else
                dist = enemy->dist;
                size = dist / 64;
                if (size > 7) {
                    size = 7;
                }
                if (size < 0) {
                    size = 0;
                }
                size = g_SubMarkerSizes[size];
#endif
                prim->x0 = x - size;
                prim->y0 = y - size;
#ifdef RETAIL_JP
                prim->x1 = x + size;
                prim->y1 = y - size;
#else
                prim->y1 = y - size;
                prim->x1 = x + size;
#endif
                prim->x2 = x + size;
                prim->y2 = y + size;
                *(u_long*)prim = SUB_LENGTH(LINE_F3);
                *(u_long*)last = (getlen(last) << 24) | SUB_ADDR(prim);
                last = prim;
                prim++;
                prim->x0 = x - size;
                prim->y0 = y - size;
                prim->x1 = x - size;
                prim->y1 = y + size;
                prim->x2 = x + size;
                prim->y2 = y + size;
                *(u_long*)prim = SUB_LENGTH(LINE_F3);
                *(u_long*)last = (getlen(last) << 24) | SUB_ADDR(prim);
                last = prim;
                prim++;
            }
        }
        enemy++;
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);
    *(u_long*)last |= 0xFFFFFF;
}
