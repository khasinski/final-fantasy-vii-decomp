//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Shows or hides one part of the display.
void SubSetHudLayer(u32 idx, s32 enable) {
    if (idx >= SUB_LAYERS) {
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

// Shows one of the messages in the middle; 0 is none.
void SubShowMessage(s32 idx) {
    setaddr(&g_SubHudOt[SUB_LAYER_MESSAGE], &g_SubHudOt[SUB_LAYER_MESSAGE + 1]);
    if (idx != 0) {
        SubPrimSpan* span = &g_SubMessagePrims[idx];
        void* head = span->head;
        void* tail = span->tail;
        if (head != NULL && tail != NULL) {
            addPrims(&g_SubHudOt[SUB_LAYER_MESSAGE], head, tail);
        }
    }
}

// The same for a second message, which is the score.
void SubShowSecondMessage(s32 idx) {
    setaddr(&g_SubHudOt[SUB_LAYER_SECOND_MESSAGE], &g_SubHudOt[SUB_LAYER_SECOND_MESSAGE + 1]);
    if (idx != 0) {
        SubPrimSpan* span = &g_SubMessagePrims[idx];
        void* head = span->head;
        void* tail = span->tail;
        if (head != NULL && tail != NULL) {
            addPrims(&g_SubHudOt[SUB_LAYER_SECOND_MESSAGE], head, tail);
        }
    }
}

// Shows what the player is warned of, and makes the alert music louder the more there is.
void SubUpdateAlertPrims(void) {
    u32 flags = g_SubPlayer.alerts;
    s32 level = 0;

    if (flags & SUB_ALERT_FLOOR_MASK) {
        SubModeSprite* prim = &g_SubAlertSprites[0];
        g_SubAlertSprites[0].sprite.clut = g_SubGaugeTimInfo.clut + 3;
        if (flags & SUB_ALERT_FLOOR_HIT) {
            g_SubAlertSprites[0].sprite.clut = g_SubGaugeTimInfo.clut + 1;
        }
        addPrim(&g_SubAlertOt[0], prim);
        level = 1;
    }
    if (flags & SUB_ALERT_MINE) {
        addPrim(&g_SubAlertOt[1], &g_SubAlertSprites[1]);
        level += 2;
    }
    if (flags & SUB_ALERT_ENEMY) {
        addPrim(&g_SubAlertOt[2], &g_SubAlertSprites[2]);
        level += 3;
    }
    if (flags & SUB_ALERT_TORPEDO) {
        addPrim(&g_SubAlertOt[2], &g_SubAlertSprites[3]);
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
