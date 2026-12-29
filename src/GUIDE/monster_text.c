//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"

// The five pages of text about a monster.

#define LINE_WIDTH 37 // a list goes on in the next line at the first slash behind this column

enum { MONSTER_VALUES, MONSTER_ITEMS, MONSTER_ELEMENTS, MONSTER_STATUS, MONSTER_ATTACKS };

GuideMonster* g_Monsters;
char (*g_AreaNames)[32];
s32 g_MonsterCursor;

extern GuideWindow g_Window3, g_Window4;
extern GuideList g_HeroDetailScript[], g_HeroPageScript[];
extern s16 g_MonsterList[MONSTERS];
extern char g_MonsterTextBuf[1024];
extern char g_FullSpace[], g_FullSpaceNewline[];
// The long labels stand apart from the table of this switch on the disc.
extern char g_NameLabel[], g_LevelLabel[], g_ExperienceLabel[], g_AreaLabel[], g_StatusLabel[], g_StatusIndent[],
    g_AttackLabel[], g_AttackNextLine[];

void GuideFormatMonsterDetail(s32 page) {
    char line[180];
    s32 monster = g_MonsterList[g_MonsterCursor];
    s32 i;                // at last the length of the attacks in the line
    s32 column, position; // in the line

    GuideOpenWindow(&g_Window3, g_HeroDetailScript);
    GuideResetWindow(&g_Window3);
    memset(g_MonsterTextBuf, 0, sizeof(g_MonsterTextBuf));
    switch (page) {
    case MONSTER_VALUES:
        strcat(g_MonsterTextBuf, g_NameLabel);
        strcat(g_MonsterTextBuf, g_Monsters[monster].name);
        strcat(g_MonsterTextBuf, "~f\x0f　\n");
        strcat(g_MonsterTextBuf, g_LevelLabel);
        strcat(g_MonsterTextBuf, g_Monsters[monster].level);
        strcat(g_MonsterTextBuf, g_FullSpace);
        strcat(g_MonsterTextBuf, g_ExperienceLabel);
        strcat(g_MonsterTextBuf, g_Monsters[monster].experience);
        strcat(g_MonsterTextBuf, g_FullSpaceNewline);
        strcat(g_MonsterTextBuf, "ＨＰ　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].hp);
        strcat(g_MonsterTextBuf, g_FullSpace);
        strcat(g_MonsterTextBuf, "ＡＰ　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].ap);
        strcat(g_MonsterTextBuf, g_FullSpace);
        strcat(g_MonsterTextBuf, "ＭＰ　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].mp);
        strcat(g_MonsterTextBuf, g_FullSpace);
        strcat(g_MonsterTextBuf, "ギル　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].gil);
        strcat(g_MonsterTextBuf, g_FullSpaceNewline);
        strcat(g_MonsterTextBuf, g_AreaLabel);
        for (i = 0; i < g_Monsters[monster].areaCount; i++) {
            strcat(g_MonsterTextBuf, g_AreaNames[g_Monsters[monster].areas[i].id]);
            if (i != g_Monsters[monster].areaCount - 1) {
                strcat(g_MonsterTextBuf, "/");
            }
        }
        break;
    case MONSTER_ITEMS:
        strcat(g_MonsterTextBuf, "お宝　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].treasure);
        strcat(g_MonsterTextBuf, g_FullSpaceNewline);
        strcat(g_MonsterTextBuf, "盗む　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].steal);
        strcat(g_MonsterTextBuf, g_FullSpaceNewline);
        strcat(g_MonsterTextBuf, "変化　");
        strcat(g_MonsterTextBuf, g_Monsters[monster].morph);
        break;
    case MONSTER_ELEMENTS:
        strcat(g_MonsterTextBuf, "属性　");
        i = 0;
        memset(line, 0, sizeof(line));
        column = 0;
        position = 0;
        while (g_Monsters[monster].elements[i] != 0) {
            if (g_Monsters[monster].elements[i] == '/' && column >= LINE_WIDTH) {
                strcat(line, "\n");
                strcat(g_MonsterTextBuf, line);
                memset(line, 0, sizeof(line));
                strcat(line, "　　　");
                position = 6;
                column = 0;
            } else {
                column++;
                line[position++] = g_Monsters[monster].elements[i];
            }
            i++;
        }
        if (g_Monsters[monster].elements[0] != 0) {
            strcat(g_MonsterTextBuf, line);
        } else {
            strcat(g_MonsterTextBuf, "なし");
        }
        break;
    case MONSTER_STATUS:
        strcat(g_MonsterTextBuf, g_StatusLabel);
        i = 0;
        memset(line, 0, sizeof(line));
        column = 0;
        position = 0;
        while (g_Monsters[monster].status[i] != 0) {
            if (g_Monsters[monster].status[i] == '/' && column >= LINE_WIDTH) {
                strcat(line, "\n");
                strcat(g_MonsterTextBuf, line);
                memset(line, 0, sizeof(line));
                strcat(line, g_StatusIndent);
                position = 16;
                column = 0;
            } else {
                column++;
                line[position++] = g_Monsters[monster].status[i];
            }
            i++;
        }
        if (g_Monsters[monster].status[0] != 0) {
            strcat(g_MonsterTextBuf, line);
        } else {
            strcat(g_MonsterTextBuf, "なし");
        }
        break;
    case MONSTER_ATTACKS:
        strcat(g_MonsterTextBuf, g_AttackLabel);
        strcat(g_MonsterTextBuf, g_Monsters[monster].attacks[0]);
        i = strlen(g_Monsters[monster].attacks[0]);
        if (g_Monsters[monster].attacks[1][0] != 0) {
            strcat(g_MonsterTextBuf, "/");
            strcat(g_MonsterTextBuf, g_Monsters[monster].attacks[1]);
            i += strlen(g_Monsters[monster].attacks[1]);
        }
        if (g_Monsters[monster].attacks[2][0] != 0) {
            if (i > 30) {
                strcat(g_MonsterTextBuf, g_AttackNextLine);
            } else {
                strcat(g_MonsterTextBuf, "/");
            }
            strcat(g_MonsterTextBuf, g_Monsters[monster].attacks[2]);
        }
        if (g_Monsters[monster].attacks[0][0] == 0 && g_Monsters[monster].attacks[1][0] == 0 &&
            g_Monsters[monster].attacks[2][0] == 0) {
            strcat(g_MonsterTextBuf, "なし");
        }
        break;
    }
    GuideCloseWindow(&g_Window4);
    GuideOpenWindow(&g_Window4, g_HeroPageScript);
    GuideResetWindow(&g_Window4);
    GuideFormatPageNumber(page, 1);
}
