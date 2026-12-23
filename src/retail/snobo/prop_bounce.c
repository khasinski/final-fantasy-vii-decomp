//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 pad01[0x27];
    /* 0x28 */ s32 posX;
    /* 0x2C */ s32 posY;
    /* 0x30 */ s32 posZ;
    /* 0x34 */ u8 pad34[0x38];
    /* 0x6C */ s32 velX;
    /* 0x70 */ s32 velY;
    /* 0x74 */ s32 velZ;
    /* 0x78 */ u8 pad78[0x0C];
    /* 0x84 */ s16 timer;
    /* 0x86 */ s16 pad86[2];
    /* 0x8A */ s16 fadeTimer;
} SnowBounceProp;

void SnowPropBounce(SnowBounceProp* prop) {
    if (prop->timer++ > 40) {
        if (prop->fadeTimer++ > 30) {
            prop->active = 0;
            return;
        }
    }
    prop->posX += prop->velX;
    prop->posY += prop->velY;
    prop->posZ += prop->velZ;
    prop->velY += 4096;
}
