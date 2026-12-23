//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>
#include <libgpu.h>

typedef struct {
    void* head;
    void* tail;
} SubPrimSpan;

extern u_long g_SubHudOt[];
extern SubPrimSpan g_SubHudPrims[];
extern SubPrimSpan g_SubOverlayPrims[];

extern u32 g_SubAlertFlags;
extern s16 g_SubAlertBaseClut;
extern s32 g_SubAlertVolume;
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

#ifdef RETAIL_JP
#define SUB_ALERT_SONAR_MASK 0x0003
#define SUB_ALERT_SONAR_HIGH 0x0002
#define SUB_ALERT_LOCK_MASK  0x0004
#define SUB_ALERT_WARN_MASK  0x0400
#define SUB_ALERT_CRIT_MASK  0x0800
#else
#define SUB_ALERT_SONAR_MASK 0x0300
#define SUB_ALERT_SONAR_HIGH 0x0200
#define SUB_ALERT_LOCK_MASK  0x0400
#define SUB_ALERT_WARN_MASK  0x4000
#define SUB_ALERT_CRIT_MASK  0x8000
#endif

void SubUpdateAlertPrims(void) {
    u32 flags = g_SubAlertFlags;
    s32 level = 0;

    if (flags & SUB_ALERT_SONAR_MASK) {
        u_long* prim = &g_SubAlertPrim0;
        g_SubAlertPrim0Clut = g_SubAlertBaseClut + 3;
        if (flags & SUB_ALERT_SONAR_HIGH) {
            g_SubAlertPrim0Clut = g_SubAlertBaseClut + 1;
        }
        addPrim(&g_SubHudOt[20], prim);
        level = 1;
    }
    if (flags & SUB_ALERT_LOCK_MASK) {
        addPrim(&g_SubHudOt[21], &g_SubAlertPrim1);
        level += 2;
    }
    if (flags & SUB_ALERT_WARN_MASK) {
        addPrim(&g_SubHudOt[22], &g_SubAlertPrim2);
        level += 3;
    }
    if (flags & SUB_ALERT_CRIT_MASK) {
        addPrim(&g_SubHudOt[22], &g_SubAlertPrim3);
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
