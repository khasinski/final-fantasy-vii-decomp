//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>
#include <libetc.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} CondorSoundCmd;

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x04];
    /* 0x06 */ u16 unitId;
    /* 0x08 */ u8 pad08[0x2C];
    /* 0x34 */ u16 unk34;
    /* 0x36 */ u8 pad36[0x12];
    /* 0x48 */ u16 posX;
    /* 0x4A */ u16 posY;
    /* 0x4C */ u8 pad4C[0x2C];
} CondorUnit;

typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 unitId;
    /* 0x06 */ s16 unk34;
} CondorSavedUnit;

extern s16 g_CondorSoundCmd[1];
extern s32 g_CondorSoundParam1;
extern s32 g_CondorMode;
extern s16 g_CondorUploadIconId;
extern CondorUnit g_CondorUnits[];
extern CondorSavedUnit g_CondorSavedUnits[];

void CondorUpdateFrame(void);
void CondorSubmitSound(void);
s32 CondorCheckOverlayBusy(void);
void CondorStepOverlay(s32 arg);
void CondorInitHudSprites(void);

void CondorRunFrame(s16 input) {
    u32 akbSize;
    s16 i;
    CondorUnit* unit;
    CondorSavedUnit* dst;
    u8* akbBase;

    switch (input) {
    case 0:
        CondorUpdateFrame();
        break;
    case 1:
        DrawSync(0);
        g_CondorSoundCmd[0] = 0xF0;
        CondorSubmitSound();
        SetDispMask(0);
        while (CondorCheckOverlayBusy() != 0) {
            CondorStepOverlay(0);
        }
        CondorInitHudSprites();
        if (g_CondorMode == 1) {
            u8* base = (u8*)0x80188000;
            u32 size = *(u32*)base;
            if (size & 3) {
                size &= ~3;
                size += 4;
            }
            g_CondorSoundCmd[0] = 0x10;
            g_CondorSoundParam1 = (s32)(base + size);
        } else {
            akbSize = *(u32*)0x8018800C;
            if (akbSize & 3) {
                akbSize &= ~3;
                akbSize += 4;
            }
            g_CondorSoundCmd[0] = 0x10;
            g_CondorSoundParam1 = (s32)((u8*)0x80188000 + akbSize);
        }
        CondorSubmitSound();
        break;
    case 2:
        DrawSync(0);
        g_CondorSoundCmd[0] = 0xF0;
        CondorSubmitSound();
        SetDispMask(0);
        if (g_CondorMode == 1) {
            g_CondorMode = 0;
        } else {
            g_CondorMode = 1;
        }
        CondorInitHudSprites();
        if (g_CondorMode == 1) {
            akbSize = *(u32*)0x8018800C;
            if (akbSize & 3) {
                akbSize &= ~3;
                akbSize += 4;
            }
            g_CondorSoundCmd[0] = 0x10;
            g_CondorSoundParam1 = (s32)((u8*)0x80188000 + akbSize);
        } else {
            u8* base = (u8*)0x80188000;
            u32 size = *(u32*)base;
            if (size & 3) {
                size &= ~3;
                size += 4;
            }
            g_CondorSoundCmd[0] = 0x10;
            g_CondorSoundParam1 = (s32)(base + size);
        }
        CondorSubmitSound();
        g_CondorUploadIconId = 12;
        break;
    case 3:
        DrawSync(0);
        g_CondorSoundCmd[0] = 0xF0;
        CondorSubmitSound();
        SetDispMask(0);
        unit = g_CondorUnits;
        dst = g_CondorSavedUnits;
        for (i = 0; i < 20; i++, unit++) {
            if (unit->flags != 0) {
                dst->x = unit->posX;
                dst->y = 0x400 - unit->posY;
                dst->unitId = unit->unitId;
                dst->unk34 = unit->unk34;
                dst++;
            }
        }
        dst->x = -1;
        akbBase = (u8*)0x80188000;
        {
            u32 size = *(u32*)akbBase;
            if (size & 3) {
                size &= ~3;
                size += 4;
            }
            g_CondorSoundCmd[0] = 0x10;
            g_CondorSoundParam1 = (s32)(akbBase + size);
        }
        CondorSubmitSound();
        CondorInitHudSprites();
        {
            u32 size = *(u32*)akbBase;
            if (size & 3) {
                size &= ~3;
                size += 4;
            }
            g_CondorSoundCmd[0] = 0x10;
            g_CondorSoundParam1 = (s32)(akbBase + size);
        }
        CondorSubmitSound();
        break;
    default:
        DrawSync(0);
        g_CondorSoundCmd[0] = 0xF0;
        CondorSubmitSound();
        break;
    }

    DrawSync(0);
}
