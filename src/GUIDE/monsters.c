//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "guide.h"

#define MONSTERS 296

typedef struct {
    u16 id;
    u16 pad;
} GuideSortEntry;

typedef struct {
    char name[32];
    char level[4];
    char hp[10];
    char mp[6];
    char experience[8];
    char ap[6];
    char gil[6];
    char items[3][64];
    char details[396];
    s32 areaCount;
    struct {
        s32 id;
    } areas[15];
} GuideMonster;

GuideMonster* g_Monsters;
s32 g_MonsterSort;
s32 g_MonsterReverse;
s32 g_MonsterArea;
s32 g_MonsterCount;
s32 g_MonsterScroll;

extern s16 g_MonsterList[MONSTERS];
extern GuideSortEntry g_SortLevel[MONSTERS];
extern GuideSortEntry g_SortExperience[MONSTERS];
extern GuideSortEntry g_SortHP[MONSTERS];
extern GuideSortEntry g_SortMP[MONSTERS];

void GuideListMonsters(void) {
    s32 i;
    s32 j;
    s32 count;
    GuideSortEntry* order;

    // Modes 0 and 1 visit the records directly. The four tables on disc each
    // repeat record 48 and leave out 49. Preserve that order in both directions.
    switch (g_MonsterSort) {
    case 0:
        count = i = 0;
        g_MonsterScroll = 0;
        for (; i < MONSTERS; i++) {
            for (j = 0; j < g_Monsters[i].areaCount; j++) {
                if (g_MonsterArea == g_Monsters[i].areas[j].id) {
                    g_MonsterList[count++] = i;
                }
            }
        }
        g_MonsterCount = count;
        return;
    case 1:
        if (!g_MonsterReverse) {
            for (i = MONSTERS - 1; i >= 0; i--) {
                g_MonsterList[i] = i;
            }
        } else {
            for (i = MONSTERS - 1; i >= 0; i--) {
                g_MonsterList[i] = -i + (MONSTERS - 1);
            }
        }
        return;
    case 2:
        order = g_SortLevel;
        break;
    case 3:
        order = g_SortExperience;
        break;
    case 4:
        order = g_SortHP;
        break;
    case 5:
        order = g_SortMP;
        break;
    }
    if (!g_MonsterReverse) {
        for (i = 0; i < MONSTERS; i++) {
            g_MonsterList[i] = order[i].id;
        }
    } else {
        for (i = 0; i < MONSTERS; i++) {
            g_MonsterList[i] = order[MONSTERS - 1 - i].id;
        }
    }
}
