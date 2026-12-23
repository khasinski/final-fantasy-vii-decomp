//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x22];
    /* 0x22 */ s16 rotY;
    /* 0x24 */ s16 rotZ;
    /* 0x26 */ u8 pad26[0x60];
    /* 0x86 */ s16 swayPhase;
} SnowProp;

void SnowPropSway(SnowProp* prop) {
    prop->rotY = rsin(rsin(prop->swayPhase++ << 5) >> 4) >> 3;
    prop->rotZ = 0;
}
