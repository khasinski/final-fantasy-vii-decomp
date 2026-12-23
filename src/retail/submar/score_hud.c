//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>
#include <libgpu.h>

#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define SUB_SCORE_BLANK_DIGIT 15
#else
#define SUB_SCORE_BLANK_DIGIT 12
#endif

typedef struct {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 z;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 hp;
    /* 0x14 */ u8 pad14[0x20];
    /* 0x34 */ s32 flags;
#if defined(RETAIL_JP)
    /* 0x38 */ u8 pad38[0x38];
#else
    /* 0x38 */ u8 pad38[0x3C];
#endif
} SubEnemy;

extern SubEnemy g_SubEnemies[12];
extern s32 g_SubTotalEnemyHp;
extern s32 g_SubPlayerHp;
extern s32 g_SubBonusScore;
extern s32 g_SubElapsedSec;
extern SPRT g_SubScoreDigits[5];

void SubUpdateScoreHud(void) {
    s32 score;
    s32 disp;
    s32 digit;
    s32 leadZero;
    SubEnemy* enemy;

    score = 0;
    enemy = g_SubEnemies;
    do {
        if (enemy->flags & 3) {
            score += enemy->hp;
        }
        enemy++;
    } while (enemy < &g_SubEnemies[12]);

    score = g_SubTotalEnemyHp - score;
    score += g_SubPlayerHp;
    score += g_SubBonusScore;
    score -= g_SubElapsedSec * 100;
    if (score < 0) {
        score = 0;
    }
    if (score > 99999) {
        score = 99999;
    }

    leadZero = 1;

    digit = score / 10000;
    disp = digit;
    if (digit == 0) {
        disp = SUB_SCORE_BLANK_DIGIT;
    } else {
        leadZero = 0;
    }
    score -= digit * 10000;
    g_SubScoreDigits[0].u0 = disp << 4;

    digit = score / 1000;
    disp = digit;
    if (digit == 0 && leadZero == 1) {
        disp = SUB_SCORE_BLANK_DIGIT;
    } else {
        leadZero = 0;
    }
    score -= digit * 1000;
    g_SubScoreDigits[1].u0 = disp << 4;

    digit = score / 100;
    disp = digit;
    if (digit == 0 && leadZero == 1) {
        disp = SUB_SCORE_BLANK_DIGIT;
    } else {
        leadZero = 0;
    }
    score -= digit * 100;
    g_SubScoreDigits[2].u0 = disp << 4;

    digit = score / 10;
    disp = digit;
    if (digit == 0 && leadZero == 1) {
        disp = SUB_SCORE_BLANK_DIGIT;
    }
    digit = score - digit * 10;
    g_SubScoreDigits[3].u0 = disp << 4;

    g_SubScoreDigits[4].u0 = digit << 4;
}
