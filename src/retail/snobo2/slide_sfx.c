//! PSYQ=3.5

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x0C];
    /* 0x0C */ u8 state;
    /* 0x0D */ u8 pad0D[0x05];
    /* 0x12 */ s16 airTimer;
    /* 0x14 */ s16 speed;
} SnoboPlayerSfx;

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} SnoboSoundPacket;

extern s16 g_SnoboSlideSfxTable[];
extern u8 g_SnoboSurfaceType;
extern s16 g_SnoboCurSlideSfx;
extern s16 g_SnoboCurSlideVol;
extern SnoboSoundPacket g_SnoboSoundCmd;

void SnoboSubmitSound(void);

void SnoboUpdateSlideSfx(SnoboPlayerSfx* player) {
    s16 sfx;
    s16 vol;

    if (player->airTimer < 9) {
        sfx = g_SnoboSlideSfxTable[player->state];
        if (g_SnoboSlideSfxTable[player->state] == 0xED && (g_SnoboSurfaceType & 4)) {
            sfx = 0x105;
        }
    } else {
        sfx = 0;
    }

    if (sfx != g_SnoboCurSlideSfx) {
        g_SnoboCurSlideSfx = sfx;
        if (sfx == 0) {
            g_SnoboSoundCmd.cmd = 0xA4;
            g_SnoboCurSlideVol = 0;
            g_SnoboSoundCmd.param1 = 1;
            g_SnoboSoundCmd.param2 = 0;
        } else {
            g_SnoboSoundCmd.cmd = 0x28;
            g_SnoboSoundCmd.param1 = 0x40;
            g_SnoboSoundCmd.param2 = sfx;
        }
        SnoboSubmitSound();
    }

    if (sfx != 0) {
        vol = player->speed >> 3;
        if (vol >= 128) {
            vol = 127;
        }
        if (vol != g_SnoboCurSlideVol) {
            g_SnoboSoundCmd.cmd = 0xA0;
            g_SnoboCurSlideVol = vol;
            g_SnoboSoundCmd.param1 = vol;
            SnoboSubmitSound();
        }
    }
}
