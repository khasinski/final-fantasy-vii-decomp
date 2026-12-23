//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

void SubInitWaypoints(SubWaypoint* wp) {
    do {
        u32 next;

        wp->x <<= 18;
        next = wp->next.idx;
        wp->y <<= 18;
        wp->z <<= 18;
        if (next > 128) {
            next = 0;
        }
        wp->next.ptr = &g_SubWaypoints[next];
        wp++;
    } while (wp < &g_SubWaypoints[128]);
}
