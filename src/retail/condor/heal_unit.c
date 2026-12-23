//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x0E];
    /* 0x10 */ u8 curHp;
    /* 0x11 */ u8 maxHp;
    /* 0x12 */ u8 pad12[0x36];
    /* 0x48 */ u16 x;
    /* 0x4A */ u16 y;
} CondorUnit;

typedef struct {
    /* 0x00 */ s16 timer;
    /* 0x02 */ s16 value;
    /* 0x04 */ u16 x;
    /* 0x06 */ u16 y;
} CondorPopup;

typedef struct {
    /* 0x00 */ u16 id;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 arg1;
    /* 0x08 */ s32 arg2;
} CondorSfxCmd;

extern CondorPopup g_CondorPopups[16];
extern CondorSfxCmd g_CondorSfxCmd;
extern s16 g_CondorSelectedUnit;
extern u16 g_CondorHealAmount;

void CondorInitPopupDigits(s32 slot, s16 value);
void CondorPlaySfx(void);
void CondorDrawUnitHpText(void);

static inline s16 CondorFindFreePopup(void) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (g_CondorPopups[i].timer == 0) {
            return i;
        }
    }
    return 0xFF;
}

void CondorHealUnit(CondorUnit* unit) {
    s16 heal;
    s16 slot;
    s16 hp;

    heal = g_CondorHealAmount;
    unit->flags &= 0xBF;

    slot = CondorFindFreePopup();
    if (slot != 0xFF) {
        g_CondorPopups[slot].timer = -0x7FFF;
        g_CondorPopups[slot].value = heal;
        g_CondorPopups[slot].x = unit->x;
        g_CondorPopups[slot].y = unit->y;
        CondorInitPopupDigits(slot, heal);
    }

    g_CondorSfxCmd.id = 0x2B;
    g_CondorSfxCmd.arg1 = 0x40;
    g_CondorSfxCmd.arg2 = 1;
    CondorPlaySfx();

    hp = unit->curHp;
    hp += heal;
    if (hp >= unit->maxHp) {
        unit->flags &= 0xBF;
        hp = unit->maxHp;
    }
    unit->curHp = hp;

    if (g_CondorSelectedUnit != -1) {
        CondorDrawUnitHpText();
    }
}
