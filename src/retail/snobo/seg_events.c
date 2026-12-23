//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x36];
    /* 0x36 */ s16 eventCount;
} SnowSegmentHeader;

typedef struct {
    /* 0x00 */ s16 type;
    /* 0x02 */ s16 offset;
    /* 0x04 */ u8 pad04[0x28];
} SnowSegmentEvent;

extern SnowSegmentEvent g_SnowSegmentEvents[];
extern s16 g_SnowEventBases[];

void SnowActivateEvent(s32 id);

void SnowTriggerSegmentEvents(SnowSegmentHeader* seg) {
    SnowSegmentEvent* item;
    s16 count;

    item = g_SnowSegmentEvents;
    for (count = seg->eventCount; --count != -1; item++) {
        SnowActivateEvent(g_SnowEventBases[item->type] + item->offset);
    }
}
