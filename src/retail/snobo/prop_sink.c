//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x1E];
    /* 0x1E */ s16 posY;
    /* 0x20 */ u8 pad20[0x04];
    /* 0x24 */ s16 rotZ;
    /* 0x26 */ u8 pad26[0x12];
    /* 0x38 */ void (*update)(void*);
    /* 0x3C */ u8 pad3C[0x48];
    /* 0x84 */ s16 phase;
} SnowProp;

void SnowPropIdle(void* prop);

void SnowPropSink(SnowProp* prop) {
    prop->posY += rsin(prop->phase++ >> 1) >> 2;
    prop->rotZ = 0;
    if (prop->posY > 0x480) {
        prop->update = SnowPropIdle;
    }
}
