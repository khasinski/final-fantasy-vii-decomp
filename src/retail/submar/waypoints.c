//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct SubWaypoint SubWaypoint;
struct SubWaypoint {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 z;
    /* 0x0C */ s32 pad0C[3];
    /* 0x18 */ union {
        u32 idx;
        SubWaypoint* ptr;
    } next;
    /* 0x1C */ s32 pad1C;
};

extern SubWaypoint g_SubWaypoints[128];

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
