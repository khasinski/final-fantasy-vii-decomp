//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

extern u_long g_SubAlertPrim0;
extern s16 g_SubAlertPrim0Clut;
extern u_long g_SubAlertPrim1;
extern u_long g_SubAlertPrim2;
extern u_long g_SubAlertPrim3;

void SubSetHudLayer(u32 idx, s32 enable) {
    if (idx >= 20) {
        return;
    }
    setaddr(&g_SubHudOt[idx], &g_SubHudOt[idx + 1]);
    if (enable == 1) {
        SubPrimSpan* span = &g_SubHudPrims[idx];
        void* head = span->head;
        void* tail = span->tail;
        if (head != NULL && tail != NULL) {
            addPrims(&g_SubHudOt[idx], head, tail);
        }
    }
}

void SubSetHudOverlayA(s32 idx) {
    setaddr(&g_SubHudOt[16], &g_SubHudOt[17]);
    if (idx != 0) {
        SubPrimSpan* span = &g_SubOverlayPrims[idx];
        void* head = span->head;
        void* tail = span->tail;
        if (head != NULL && tail != NULL) {
            addPrims(&g_SubHudOt[16], head, tail);
        }
    }
}

void SubSetHudOverlayB(s32 idx) {
    setaddr(&g_SubHudOt[17], &g_SubHudOt[18]);
    if (idx != 0) {
        SubPrimSpan* span = &g_SubOverlayPrims[idx];
        void* head = span->head;
        void* tail = span->tail;
        if (head != NULL && tail != NULL) {
            addPrims(&g_SubHudOt[17], head, tail);
        }
    }
}

void SubUpdateAlertPrims(void) {
    u32 flags = g_SubPlayer.alerts;
    s32 level = 0;

    if (flags & SUB_ALERT_HULL_MASK) {
        u_long* prim = &g_SubAlertPrim0;
        g_SubAlertPrim0Clut = g_SubMapTimInfo.clut + 3;
        if (flags & SUB_ALERT_HULL_HIGH) {
            g_SubAlertPrim0Clut = g_SubMapTimInfo.clut + 1;
        }
        addPrim(&g_SubAlertOt[0], prim);
        level = 1;
    }
    if (flags & SUB_ALERT_SCRAPE) {
        addPrim(&g_SubAlertOt[1], &g_SubAlertPrim1);
        level += 2;
    }
    if (flags & SUB_ALERT_ENEMY) {
        addPrim(&g_SubAlertOt[2], &g_SubAlertPrim2);
        level += 3;
    }
    if (flags & SUB_ALERT_TORPEDO) {
        addPrim(&g_SubAlertOt[2], &g_SubAlertPrim3);
        level += 5;
    }

    if (level != 0) {
        level <<= 3;
        if (level > 127) {
            level = 127;
        }
    } else {
        level = 1;
    }
    g_SubAlertVolume = level;
}
