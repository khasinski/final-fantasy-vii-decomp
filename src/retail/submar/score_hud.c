//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define SUB_SCORE_BLANK_DIGIT 15
#else
#define SUB_SCORE_BLANK_DIGIT 12
#endif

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
    score += g_SubPlayer.hp;
    score += g_SubTimeBonus;
    score -= g_SubShots * 100;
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
