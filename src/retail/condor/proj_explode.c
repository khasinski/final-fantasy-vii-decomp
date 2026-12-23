//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} CondorSoundCmd;

typedef struct {
    /* 0x00 */ s16 posX;
    /* 0x02 */ s16 posY;
    /* 0x04 */ s16 posZ;
    /* 0x06 */ u16 pad06;
    /* 0x08 */ u8 active;
    /* 0x09 */ u8 pad09[2];
    /* 0x0B */ u8 atk;
    /* 0x0C */ u8 unitClass;
    /* 0x0D */ u8 pad0D[3];
} CondorExplosion;

typedef struct {
    /* 0x00 */ u8 pad00[0x12];
    /* 0x12 */ u8 atk;
    /* 0x13 */ u8 pad13[0x30];
    /* 0x43 */ u8 unitClass;
    /* 0x44 */ u8 pad44[0x04];
    /* 0x48 */ u16 posX;
    /* 0x4A */ u8 pad4A[0x06];
    /* 0x50 */ s16 velX;
    /* 0x52 */ s16 velY;
    /* 0x54 */ s16 velZ;
} CondorUnit;

extern CondorExplosion g_CondorExplosions[8];
extern s16 g_CondorSoundCmd;
extern s32 g_CondorSoundParam1;
extern s32 g_CondorSoundParam2;

void CondorSubmitSound(void);

s32 CondorProjExplode(CondorUnit* unit) {
    s16 i;
    u16 pan;
    CondorExplosion* exp;

    exp = g_CondorExplosions;
    for (i = 0; i < 8; i++, exp++) {
        if (exp->active == 0xFF) {
            pan = unit->posX;
            g_CondorSoundCmd = 0x29;
            g_CondorSoundParam1 = 0x40;
            g_CondorSoundParam2 = 0;
            CondorSubmitSound();

            g_CondorSoundCmd = 0x29;
            g_CondorSoundParam2 = 0x0F;
            g_CondorSoundParam1 = (pan & 0x1FF) >> 2;
            CondorSubmitSound();

            g_CondorExplosions[i].active = 0;
            g_CondorExplosions[i].posX = unit->velX;
            g_CondorExplosions[i].posY = unit->velY;
            g_CondorExplosions[i].posZ = unit->velZ;
            g_CondorExplosions[i].atk = unit->atk;
            g_CondorExplosions[i].unitClass = unit->unitClass;
            return 1;
        }
    }

    return 0;
}
