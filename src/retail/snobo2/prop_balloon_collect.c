//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 hitFlags;
    /* 0x02 */ s16 triggerId;
    /* 0x04 */ u16 frameId;
    /* 0x06 */ u8 pad06[0x26];
    /* 0x2C */ s32 posY;
    /* 0x30 */ u8 pad30[0x08];
    /* 0x38 */ void (*update)(void*);
    /* 0x3C */ s32 kind;
    /* 0x40 */ u8 pad40[0x44];
    /* 0x84 */ s16 phase;
} Snow2Prop;

extern s16 g_Snow2FinishFlag;
extern s16 g_Snow2SpecialFlag;
extern u16 g_Snow2BalloonScore;
extern u16 g_Snow2BalloonPoints[];
extern s16 g_Snow2TriggerId;

void Snow2PlaySfx(s32 ch, s32 sfx, s32 vol);
void Snow2OnSpecialBalloonA(void);
void Snow2OnSpecialBalloonB(void);
void Snow2PropBalloonTriggered(void* prop);

void Snow2PropBalloonCollect(Snow2Prop* prop) {
    s16 phase;
    s32 diff;

    if (prop->hitFlags != 0) {
        prop->active = 0;
        Snow2PlaySfx(3, 0xF9, 0);
        switch (prop->kind) {
            case 3:
                Snow2OnSpecialBalloonA();
                g_Snow2FinishFlag = 1;
                break;
            case 4:
                Snow2OnSpecialBalloonB();
                g_Snow2SpecialFlag = 1;
                break;
            default:
                g_Snow2BalloonScore += g_Snow2BalloonPoints[prop->kind];
                break;
        }
    } else {
        phase = prop->phase++;
        prop->frameId = ((phase >> 3) & 3) + 0xB8;
        prop->posY += rsin(phase << 5) << 1;
        if (g_Snow2TriggerId != 0) {
            diff = g_Snow2TriggerId - prop->triggerId;
            if (diff < 0) {
                diff = -diff;
            }
            if (diff < 2) {
                prop->update = Snow2PropBalloonTriggered;
                g_Snow2TriggerId = 0;
            }
        }
    }
}
