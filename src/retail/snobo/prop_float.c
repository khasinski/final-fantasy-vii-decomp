//! PSYQ=3.5

#include <common.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 pad01[0x03];
    /* 0x04 */ s16 modelId;
    /* 0x06 */ u8 pad06[0x26];
    /* 0x2C */ s32 posY;
    /* 0x30 */ u8 pad30[0x40];
    /* 0x70 */ s32 velY;
    /* 0x74 */ u8 pad74[0x10];
    /* 0x84 */ s16 animTimer;
    /* 0x86 */ s16 pad86;
    /* 0x88 */ s16 lifeTimer;
    /* 0x8A */ s16 fadeTimer;
} SnoboFloatProp;

void SnoboUpdateFloatProp(SnoboFloatProp* prop) {
    if (prop->lifeTimer++ > 120) {
        if (prop->fadeTimer++ > 30) {
            prop->active = 0;
            return;
        }
    }
    prop->modelId = (((u16)prop->animTimer++ >> 3) & 3) + 240;
    prop->posY += prop->velY;
    prop->velY -= 2048;
}
