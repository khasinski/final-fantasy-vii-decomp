//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "audio.h"

s32 g_MonsterCursor;
s32 g_MonsterPage;
s32 g_HeroCursor;
s32 g_SublistCursor;
s32 g_MonsterSort;
s32 g_MonsterReverse;
s32 g_MonsterArea;
s32 g_AreaPage;
s32 g_PrevCursorX;
s32 g_PrevCursorY;
s32 g_MonsterCount;
s32 g_MonsterScroll;

extern GuideCursor g_Cursor[];
extern u16 g_Input1;
extern s16 g_GuideAudioState;
extern u8 g_FileOpen;
extern u8 g_DeferBodyRead;
extern void (*g_OnMonsterBankReady)(void);
extern GuideAudioFiles g_MonsterAudio;
extern GuidePage g_MonsterPageA;
extern GuidePage g_MonsterPageB;
extern GuidePage g_MonsterPageC;
extern char g_RandomBgPath[];
extern u8 g_AlternateBody[];

void GuideUpdatePagedMonsters(void);
void GuideUpdateAreaMonsters(void);
GuidePage* GuidePreviousPage(void);
void GuideCancelRead(s32 mode);
s32 rand(void);
void GuideLoadBgImage(char* path, void* dst);

void GuideUpdateMonsterList(void) {
    if (g_MonsterSort != 0) {
        GuideUpdatePagedMonsters();
    } else {
        GuideUpdateAreaMonsters();
    }
}

s32 GuideUpdateSortInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 483 && y < 43) {
        if (x != g_PrevCursorX || y != g_PrevCursorY) {
            g_MonsterSort = (x - 130) / 64;
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateOrderInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 223 && y < 43) {
        if (x != g_PrevCursorX || y != g_PrevCursorY) {
            g_MonsterReverse = (x - 130) / 48;
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateAreaInput(void) {
    s32 col;
    s32 row;

    if (g_Cursor[0].x >= 130 && g_Cursor[0].y >= 30 && g_Cursor[0].x < 484 && g_Cursor[0].y < 169) {
        if (g_Cursor[0].x != g_PrevCursorX || g_Cursor[0].y != g_PrevCursorY) {
            col = (g_Cursor[0].x - 130) / 181;
            row = (g_Cursor[0].y - 30) / 14;
            row = col + row * 2;
            g_MonsterArea = g_AreaPage * 20 + row;
            if (g_MonsterArea >= 75) {
                if (col != 0) {
                    g_MonsterArea = 74;
                } else {
                    g_MonsterArea = 73;
                }
            }
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateAreaMonsterInput(void) {
    // The original hit test reserves an 8-byte frame even though there are no spills.
    char unused[4];
    s32 count = g_MonsterCount;
    s32 height = (((count / 2 + count % 2) * 2) >> 1) * 14;
    s32 col;
    s32 row;

    if (g_Cursor[0].x >= 130 && g_Cursor[0].y >= 30 && g_Cursor[0].x < 484 && g_Cursor[0].y < height + 29) {
        col = (g_Cursor[0].x - 130) / 181;
        row = (g_Cursor[0].y - 30) / 14;
        row = col + row * 2;
        if ((g_Input1 & 0x8A0) && row < count && row >= 0) {
            g_MonsterScroll = row;
            return 0;
        }
        if (g_Cursor[0].x == g_PrevCursorX && g_Cursor[0].y == g_PrevCursorY) {
            // The original exits without assigning a result. v0 still holds the previous y.
            return;
        }
        if (g_MonsterCount == 1) {
            g_MonsterScroll = 0;
        } else {
            if (row >= g_MonsterCount) {
                if (col != 0) {
                    row = g_MonsterCount - 1;
                } else {
                    row = g_MonsterCount - 2;
                }
            }
            g_MonsterScroll = row;
        }
    }
    return 1;
}

s32 GuideUpdateHeroInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 287 && y < 169) {
        if (x != g_PrevCursorX || y != g_PrevCursorY) {
            g_HeroCursor = (y - 30) / 14;
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdateSublistInput(void) {
    s32 x = g_Cursor[0].x;
    s32 y;

    if (x >= 130 && (y = g_Cursor[0].y) >= 30 && x < 484 && y < 155) {
        if (x != g_PrevCursorX || y != g_PrevCursorY) {
            g_SublistCursor = (x - 130) / 177 + ((y - 30) / 14) * 2;
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

s32 GuideUpdatePagedMonsterInput(void) {
    s32 col;
    s32 row;

    if (g_Cursor[0].x >= 130 && g_Cursor[0].y >= 30 && g_Cursor[0].x < 484 && g_Cursor[0].y < 169) {
        if (g_Cursor[0].x != g_PrevCursorX || g_Cursor[0].y != g_PrevCursorY) {
            col = (g_Cursor[0].x - 130) / 181;
            row = (g_Cursor[0].y - 30) / 14;
            row = col + row * 2;
            g_MonsterCursor = g_MonsterPage * 20 + row;
            if (g_MonsterCursor >= 296) {
                if (col != 0) {
                    g_MonsterCursor = 295;
                } else {
                    g_MonsterCursor = 294;
                }
            }
        }
        if (g_Input1 & 0x8A0) {
            return 0;
        }
    }
    return 1;
}

void GuideTransferMonsterBank(void) {
    if (g_GuideAudioState != 3) {
        GuideTransferBank(&g_MonsterAudio);
    }
}

void GuideLeaveMonsterPage(s32 page, s32 flag) {
    if (flag == -1) {
        if (GuidePreviousPage() != &g_MonsterPageA &&
            GuidePreviousPage() != &g_MonsterPageB &&
            GuidePreviousPage() != &g_MonsterPageC) {
            if (g_FileOpen == 1) {
                GuideCancelRead(0);
            } else {
                g_RandomBgPath[10] = (rand() % 9) + '1';
                GuideLoadBgImage(g_RandomBgPath, g_AlternateBody);
            }
            if (g_GuideAudioState != 3) {
                GuideOpenArchive("NPK_DF2.NPK");
                g_DeferBodyRead = 1;
                GuideBeginBank(&g_MonsterAudio);
                g_OnMonsterBankReady = GuideTransferMonsterBank;
            }
        }
    }
}
