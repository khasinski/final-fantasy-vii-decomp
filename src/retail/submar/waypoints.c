//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Turns the way points of the file into places of the game and their numbers into addresses.
void SubInitWaypoints(SubWaypoint* wp) {
    do {
        u32 next;

        wp->x <<= 18;
        next = wp->next.idx;
        wp->y <<= 18;
        wp->z <<= 18;
        if (next > SUB_WAYPOINTS) {
            next = 0;
        }
        wp->next.ptr = &g_SubWaypoints[next];
        wp++;
    } while (wp < &g_SubWaypoints[SUB_WAYPOINTS]);
}
