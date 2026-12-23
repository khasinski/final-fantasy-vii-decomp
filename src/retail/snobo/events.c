//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "snow.h"

#ifdef SNOW_SECOND_COURSE
#define SNOW_EVENT_WORDS 160
#else
#define SNOW_EVENT_WORDS 151
#endif

// Initialization clears four "seen" flags at a time. The handlers receive
// the event number and a flag indicating its first invocation.
typedef union {
    u32 words[SNOW_EVENT_WORDS];
    u8 seen[SNOW_EVENT_WORDS * 4];
} SnowEventFlags;

typedef void (*SnowEventHandler)(s16 id, s32 first);
extern SnowEventFlags g_SnowEventFlags;
extern SnowEventHandler g_SnowHandlers[];

void SnowResetEvents(void) {
    u32* word = g_SnowEventFlags.words;
    s32 i;

    for (i = LEN(g_SnowEventFlags.words) - 1; i != -1; --i) {
        *word++ = 0;
    }
    g_SnowHitSection = 0;
}

void SnowDispatchEvent(s16 id) {
    s32 first = 0;

    if (!g_SnowEventFlags.seen[id]) {
        first = 1;
        g_SnowEventFlags.seen[id] = 1;
    }
    if (g_SnowHandlers[id]) {
        g_SnowHandlers[id](id, first);
    }
}

#ifdef SNOW_SECOND_COURSE
extern s16 g_SnowPropIndex; // only cleared
#endif

void SnowClearProps(void) {
    SnowProp* prop = g_SnowProps;
    s32 i;

    for (i = LEN(g_SnowProps) - 1; i != -1; --i) {
        prop->active = 0;
        prop++;
    }
    g_SnowPropSlot = 0;
#ifdef SNOW_SECOND_COURSE
    g_SnowPropIndex = 0;
#endif
}
