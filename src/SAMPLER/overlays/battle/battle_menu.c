//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The battle menu: windows, lists, target cursor and banner. See battle_menu.h.
#include "battle/battle_menu.h"

#define OT_OVERLAY 35 // in front of every widget

s32 BattleTurnOrderGetFirst(void);
void BattleMenuManipulateInit(void);
void BattleMenuManipulateUpdate(void);
void BattleMenuManipulateClose(void);
void BattleMenuNullInit(void);
void BattleMenuNullClose(void);
void BattleMenuNullUpdate(void);
void BattleMenuTargetStatusInit(void);
void BattleMenuTargetStatusUpdate(void);
void BattleMenuTargetStatusClose(void);
void BattleMenuStatusInit(void);
void BattleMenuStatusUpdate(void);
void BattleMenuStatusClose(void);
void BattleMenuTargetCountInit(void);
void BattleMenuTargetCountUpdate(void);
void BattleMenuTargetCountClose(void);
void BattleMenuCommandInit(void);
void BattleMenuCommandUpdate(void);
void BattleMenuCommandClose(void);
void BattleMenuItemInit(void);
void BattleMenuItemUpdate(void);
void BattleMenuItemClose(void);
void BattleMenuMagicInit(void);
void BattleMenuMagicUpdate(void);
void BattleMenuMagicClose(void);
void BattleMenuChangeInit(void);
void BattleMenuChangeUpdate(void);
void BattleMenuChangeClose(void);
void BattleMenuDefendInit(void);
void BattleMenuDefendUpdate(void);
void BattleMenuDefendClose(void);
void BattleMenuSummonInit(void);
void BattleMenuSummonUpdate(void);
void BattleMenuSummonClose(void);
void BattleMenuEnemySkillInit(void);
void BattleMenuEnemySkillUpdate(void);
void BattleMenuEnemySkillClose(void);
void BattleMenuLimitInit(void);
void BattleMenuLimitUpdate(void);
void BattleMenuLimitClose(void);

ActiveCharacterData g_ActiveCharacters[NUM_PARTY];
volatile s32 g_DbIndex;
ModelScreenPos g_BattleModelScreenPos[NUM_BATTLE_UNIT];
void* g_BattlePrim;
u16 g_BattleTargetMask;
u8 s_StatusFrameSprites[] = {
#include "battle/s_StatusFrameSprites.inc"
};
u8 s_CommandFrameSprites1[172] = {
    16, 0, 0, 0, 0, 232, 0, 0, 0, 0, 0, 0, 8, 232, 52, 0, 0, 0, 0, 0, 16, 224, 0, 0, 48, 0, 0, 0, 24, 224, 52, 0, 48,
    0, 2, 0, 0, 240, 0, 0, 8, 0, 8, 0, 16, 0, 2, 0, 0, 240, 0, 0, 24, 0, 8, 0, 16, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16,
    0, 8, 0, 2, 0, 0, 224, 24, 0, 0, 0, 16, 0, 8, 0, 2, 0, 24, 240, 52, 0, 8, 0, 8, 0, 16, 0, 2, 0, 24, 240, 52, 0,
    24, 0, 8, 0, 16, 0, 2, 0, 16, 232, 8, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 24, 0, 48, 0, 16, 0, 8, 0, 0, 0, 0,
    240, 0, 0, 40, 0, 0, 0, 24, 240, 52, 0, 40, 0, 2, 0, 0, 224, 36, 0, 0, 0, 16, 0, 8, 0, 2, 0, 16, 232, 36, 0, 48,
    0, 16, 0, 8, 0, 0, 0,
};
u8 s_CommandFrameSprites2[220] = {
    20, 0, 0, 0, 0, 232, 0, 0, 0, 0, 0, 0, 8, 232, 88, 0, 0, 0, 0, 0, 16, 224, 0, 0, 48, 0, 0, 0, 24, 224, 88, 0, 48,
    0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 24, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 40, 0, 0, 0, 16,
    0, 8, 0, 2, 0, 0, 224, 56, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 72, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 240, 0, 0, 8,
    0, 8, 0, 16, 0, 2, 0, 0, 240, 0, 0, 24, 0, 8, 0, 16, 0, 2, 0, 24, 240, 88, 0, 8, 0, 8, 0, 16, 0, 2, 0, 24, 240,
    88, 0, 24, 0, 8, 0, 16, 0, 2, 0, 16, 232, 8, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 24, 0, 48, 0, 16, 0, 8, 0, 2,
    0, 16, 232, 40, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 56, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 72, 0, 48, 0, 16,
    0, 8, 0, 0, 0, 0, 240, 0, 0, 40, 0, 0, 0, 24, 240, 88, 0, 40, 0, 0, 0,
};
u8 s_CommandFrameSprites3[] = {
#include "battle/s_CommandFrameSprites3.inc"
};
u8 s_CommandFrameSprites4[] = {
#include "battle/s_CommandFrameSprites4.inc"
};
u8 s_PromptFrameSprites[116] = {
    12, 0, 0, 0, 0, 232, 0, 0, 0, 0, 0, 0, 8, 232, 48, 0, 0, 0, 0, 0, 24, 224, 48, 0, 16, 0, 0, 0, 16, 224, 0, 0, 16,
    0, 0, 0, 0, 240, 0, 0, 8, 0, 0, 0, 24, 240, 48, 0, 8, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 24,
    0, 0, 0, 16, 0, 8, 0, 2, 0, 16, 232, 8, 0, 16, 0, 16, 0, 8, 0, 2, 0, 16, 232, 24, 0, 16, 0, 16, 0, 8, 0, 0, 0, 0,
    224, 40, 0, 0, 0, 0, 0, 16, 232, 40, 0, 16, 0, 0, 0,
};
u8 s_HelpFrameSprites[] = {
#include "battle/s_HelpFrameSprites.inc"
};
u8 s_ItemFrameSprites[] = {
#include "battle/s_ItemFrameSprites.inc"
};
u8 s_MagicFrameSprites[] = {
#include "battle/s_MagicFrameSprites.inc"
};
u8 s_ActionNameFrameSprites[228] = {
    20, 0, 0, 0, 0, 232, 0, 0, 0, 0, 0, 0, 8, 232, 120, 0, 0, 0, 0, 0, 16, 224, 0, 0, 24, 0, 0, 0, 24, 224, 120, 0,
    24, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 24, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 40, 0, 0, 0,
    16, 0, 8, 0, 2, 0, 0, 224, 56, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 72, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 88, 0,
    0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 104, 0, 0, 0, 16, 0, 8, 0, 2, 0, 16, 232, 8, 0, 24, 0, 16, 0, 8, 0, 2, 0, 16,
    232, 24, 0, 24, 0, 16, 0, 8, 0, 2, 0, 16, 232, 40, 0, 24, 0, 16, 0, 8, 0, 2, 0, 16, 232, 56, 0, 24, 0, 16, 0, 8,
    0, 2, 0, 16, 232, 72, 0, 24, 0, 16, 0, 8, 0, 2, 0, 16, 232, 88, 0, 24, 0, 16, 0, 8, 0, 2, 0, 16, 232, 104, 0, 24,
    0, 16, 0, 8, 0, 2, 0, 0, 240, 0, 0, 8, 0, 8, 0, 16, 0, 2, 0, 24, 240, 120, 0, 8, 0, 8, 0, 16, 0, 0, 0,
};
u8 s_LimitFrameSprites1[212] = {
    20, 0, 0, 0, 0, 232, 0, 0, 0, 0, 0, 0, 16, 224, 0, 0, 16, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224,
    24, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 40, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 56, 0, 0, 0, 16, 0, 8, 0, 0, 0,
    0, 240, 0, 0, 8, 0, 2, 0, 16, 232, 8, 0, 16, 0, 16, 0, 8, 0, 2, 0, 16, 232, 24, 0, 16, 0, 16, 0, 8, 0, 2, 0, 16,
    232, 56, 0, 16, 0, 16, 0, 8, 0, 2, 0, 16, 232, 72, 0, 16, 0, 16, 0, 8, 0, 2, 0, 16, 232, 40, 0, 16, 0, 16, 0, 8,
    0, 2, 0, 0, 224, 72, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 88, 0, 0, 0, 16, 0, 8, 0, 0, 0, 0, 224, 104, 0, 0, 0, 0,
    0, 8, 232, 112, 0, 0, 0, 0, 0, 24, 248, 112, 0, 8, 0, 0, 0, 24, 224, 112, 0, 16, 0, 2, 0, 16, 232, 88, 0, 16, 0,
    16, 0, 8, 0, 0, 0, 24, 232, 104, 0, 16, 0, 0, 0,
};
u8 s_LimitFrameSprites2[236] = {
    22, 0, 0, 0, 0, 232, 0, 0, 0, 0, 0, 0, 16, 224, 0, 0, 32, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224,
    24, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 40, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 56, 0, 0, 0, 16, 0, 8, 0, 2, 0,
    0, 240, 0, 0, 8, 0, 8, 0, 16, 0, 0, 0, 0, 240, 0, 0, 24, 0, 2, 0, 16, 232, 8, 0, 32, 0, 16, 0, 8, 0, 2, 0, 16,
    232, 24, 0, 32, 0, 16, 0, 8, 0, 2, 0, 16, 232, 56, 0, 32, 0, 16, 0, 8, 0, 2, 0, 16, 232, 72, 0, 32, 0, 16, 0, 8,
    0, 2, 0, 16, 232, 40, 0, 32, 0, 16, 0, 8, 0, 2, 0, 0, 224, 72, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 88, 0, 0, 0,
    16, 0, 8, 0, 0, 0, 0, 224, 104, 0, 0, 0, 0, 0, 8, 232, 112, 0, 0, 0, 2, 0, 24, 240, 112, 0, 8, 0, 8, 0, 16, 0, 0,
    0, 24, 248, 112, 0, 24, 0, 0, 0, 24, 224, 112, 0, 32, 0, 2, 0, 16, 232, 88, 0, 32, 0, 16, 0, 8, 0, 0, 0, 24, 232,
    104, 0, 32, 0, 0, 0,
};
u8 s_LimitFrameSprites3[] = {
#include "battle/s_LimitFrameSprites3.inc"
};
u8 s_TargetCountFrameSprites1[220] = {
    20, 0, 0, 0, 0, 232, 0, 0, 0, 0, 2, 0, 0, 240, 0, 0, 8, 0, 8, 0, 16, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2,
    0, 0, 224, 24, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 40, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 56, 0, 0, 0, 16, 0, 8,
    0, 2, 0, 0, 224, 72, 0, 0, 0, 16, 0, 8, 0, 2, 0, 24, 240, 104, 0, 8, 0, 8, 0, 16, 0, 0, 0, 16, 224, 0, 0, 26, 0,
    0, 0, 24, 224, 104, 0, 26, 0, 0, 0, 24, 248, 104, 0, 19, 0, 0, 0, 0, 248, 0, 0, 19, 0, 2, 0, 16, 232, 8, 0, 26,
    0, 16, 0, 8, 0, 2, 0, 16, 232, 24, 0, 26, 0, 16, 0, 8, 0, 2, 0, 16, 232, 40, 0, 26, 0, 16, 0, 8, 0, 2, 0, 16,
    232, 56, 0, 26, 0, 16, 0, 8, 0, 2, 0, 16, 232, 72, 0, 26, 0, 16, 0, 8, 0, 0, 0, 8, 232, 104, 0, 0, 0, 2, 0, 0,
    224, 88, 0, 0, 0, 16, 0, 8, 0, 2, 0, 16, 232, 88, 0, 26, 0, 16, 0, 8, 0, 0, 0,
};
u8 s_TargetCountFrameSprites2[244] = {
    22, 0, 0, 0, 0, 232, 0, 0, 0, 0, 2, 0, 0, 240, 0, 0, 8, 0, 8, 0, 16, 0, 2, 0, 0, 240, 0, 0, 24, 0, 8, 0, 16, 0,
    0, 0, 0, 248, 0, 0, 40, 0, 0, 0, 16, 224, 0, 0, 48, 0, 2, 0, 0, 224, 8, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 24,
    0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 40, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 56, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0,
    224, 72, 0, 0, 0, 16, 0, 8, 0, 2, 0, 0, 224, 88, 0, 0, 0, 16, 0, 8, 0, 0, 0, 8, 232, 104, 0, 0, 0, 2, 0, 24, 240,
    104, 0, 8, 0, 8, 0, 16, 0, 2, 0, 24, 240, 104, 0, 24, 0, 8, 0, 16, 0, 0, 0, 24, 240, 104, 0, 40, 0, 0, 0, 24,
    224, 104, 0, 48, 0, 2, 0, 16, 232, 8, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 24, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16,
    232, 40, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 56, 0, 48, 0, 16, 0, 8, 0, 2, 0, 16, 232, 72, 0, 48, 0, 16, 0, 8,
    0, 2, 0, 16, 232, 88, 0, 48, 0, 16, 0, 8, 0, 0, 0,
};
u8 s_TargetStatusFrameSprites[] = {
#include "battle/s_TargetStatusFrameSprites.inc"
};
s16 g_BattleLimitMessageActive = 0;
s16 g_BattleLimitMessageCharId = 0;
s16 g_BattleLimitMessageFrames = 0;
s16 g_BattleBannerActive = 0;
s16 g_BattleBannerMessageId = 0;
BattleMenuFrame g_BattleMenuFrames[25] = {
    {
        0,
        0,
        320,
        55,
        0,
        0,
        0,
        0,
        2,
        {
            {3, 3, 137, 53},
            {137, 3, 317, 53},
        },
        s_StatusFrameSprites,
    },
    {
        72,
        4,
        60,
        56,
        0,
        0,
        0,
        0,
        1,
        {
            {3, 3, 53, 53},
        },
        s_CommandFrameSprites1,
    },
    {
        24,
        4,
        56,
        24,
        0,
        0,
        0,
        0,
        1,
        {
            {3, 3, 53, 21},
        },
        s_PromptFrameSprites,
    },
    {
        24,
        4,
        56,
        24,
        0,
        0,
        0,
        0,
        1,
        {
            {3, 3, 53, 21},
        },
        s_PromptFrameSprites,
    },
    {
        0,
        8,
        320,
        55,
        0,
        0,
        0,
        0,
        2,
        {
            {3, 3, 248, 53},
            {251, 3, 317, 53},
        },
        s_MagicFrameSprites,
    },
    {
        0,
        8,
        320,
        55,
        0,
        0,
        0,
        0,
        1,
        {
            {3, 3, 317, 53},
        },
        s_ItemFrameSprites,
    },
    {
        0,
        8,
        320,
        55,
        0,
        0,
        0,
        0,
        2,
        {
            {3, 3, 248, 53},
            {251, 3, 317, 53},
        },
        s_MagicFrameSprites,
    },
    {
        0,
        8,
        320,
        55,
        0,
        0,
        0,
        0,
        2,
        {
            {3, 3, 248, 53},
            {251, 3, 317, 53},
        },
        s_MagicFrameSprites,
    },
    {
        0,
        0,
        320,
        60,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        s_StatusFrameSprites,
    },
    {
        0,
        0,
        320,
        60,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        s_StatusFrameSprites,
    },
    {
        0,
        0,
        320,
        60,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        s_StatusFrameSprites,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        {
            {0, 0, 0, 0},
        },
        0,
    },
    {
        0,
        8,
        320,
        55,
        0,
        0,
        0,
        0,
        2,
        {
            {3, 3, 248, 53},
            {251, 3, 317, 53},
        },
        s_MagicFrameSprites,
    },
    {
        40,
        12,
        112,
        56,
        0,
        0,
        0,
        0,
        1,
        {
            {3, 3, 109, 53},
        },
        s_TargetCountFrameSprites2,
    },
    {
        80,
        12,
        160,
        56,
        0,
        0,
        16,
        56,
        1,
        {
            {3, 3, 157, 53},
        },
        s_TargetStatusFrameSprites,
    },
    {
        96,
        16,
        128,
        32,
        0,
        0,
        112,
        32,
        1,
        {
            {3, 3, 125, 29},
        },
        s_ActionNameFrameSprites,
    },
    {
        16,
        16,
        288,
        32,
        0,
        0,
        288,
        32,
        1,
        {
            {3, 3, 285, 29},
        },
        s_HelpFrameSprites,
    },
    {
        80,
        8,
        120,
        56,
        0,
        0,
        120,
        56,
        1,
        {
            {3, 3, 117, 53},
        },
        s_LimitFrameSprites3,
    },
};
void (*g_BattleMenuWidgetInit[28])(void) = {
    BattleMenuStatusInit, BattleMenuCommandInit, BattleMenuChangeInit, BattleMenuDefendInit,
    BattleMenuEnemySkillInit, BattleMenuItemInit, BattleMenuMagicInit, BattleMenuSummonInit, BattleMenuNullInit,
    BattleMenuNullInit, BattleMenuNullInit, BattleMenuTargetCountInit, BattleMenuTargetStatusInit,
    BattleMenuNullInit, BattleMenuNullInit, BattleMenuLimitInit, BattleMenuNullInit, BattleMenuNullInit,
    BattleMenuNullInit, BattleMenuManipulateInit, BattleMenuTargetCountInit, BattleMenuTargetStatusInit,
    BattleMenuNullInit, BattleMenuNullInit, BattleMenuLimitInit, BattleMenuNullInit, BattleMenuNullInit,
    BattleMenuNullInit,
};
void (*g_BattleMenuWidgetUpdate[28])(void) = {
    BattleMenuStatusUpdate, BattleMenuCommandUpdate, BattleMenuChangeUpdate, BattleMenuDefendUpdate,
    BattleMenuEnemySkillUpdate, BattleMenuItemUpdate, BattleMenuMagicUpdate, BattleMenuSummonUpdate,
    BattleMenuNullUpdate, BattleMenuNullUpdate, BattleMenuNullUpdate, BattleMenuTargetCountUpdate,
    BattleMenuTargetStatusUpdate, BattleMenuNullUpdate, BattleMenuNullUpdate, BattleMenuLimitUpdate,
    BattleMenuNullUpdate, BattleMenuNullUpdate, BattleMenuNullUpdate, BattleMenuManipulateUpdate,
    BattleMenuTargetCountUpdate, BattleMenuTargetStatusUpdate, BattleMenuNullUpdate, BattleMenuNullUpdate,
    BattleMenuLimitUpdate, BattleMenuNullUpdate, BattleMenuNullUpdate, BattleMenuNullUpdate,
};
// never read: BattleMenuWidgetClose only changes the state
void (*g_BattleMenuWidgetClose[28])(void) = {
    BattleMenuStatusClose, BattleMenuCommandClose, BattleMenuChangeClose, BattleMenuDefendClose,
    BattleMenuEnemySkillClose, BattleMenuItemClose, BattleMenuMagicClose, BattleMenuSummonClose, BattleMenuNullClose,
    BattleMenuNullClose, BattleMenuNullClose, BattleMenuTargetCountClose, BattleMenuTargetStatusClose,
    BattleMenuNullClose, BattleMenuNullClose, BattleMenuLimitClose, BattleMenuNullClose, BattleMenuNullClose,
    BattleMenuNullClose, BattleMenuManipulateClose, BattleMenuTargetCountClose, BattleMenuTargetStatusClose,
    BattleMenuNullClose, BattleMenuNullClose, BattleMenuLimitClose, BattleMenuNullClose, BattleMenuNullClose,
    BattleMenuNullClose,
};
s32 g_BattleTargetMode = 0;
s32 g_BattleTargetUnit = 0;
s32 g_BattleTargetBlinkUnit = 0;
s32 g_BattleTargetCursorUnit = 0;
u8 g_BattleTargetCountKind = 0;
s16 g_BattleTargetInvalid = 0;
s16 g_BattleMenuResetPending = 0;
u8 g_BattleTargetWork[8] = {0, 0, 0, 0, 0, 0, 0, 0}; // unused
s32 g_TargetCursorDrawn = -1;
s16 g_TargetCursorErase = 0;
u8 g_BattleTextLength = 8;
s16 g_BattleMenuBusy = 0;
u8 g_BattleWidgetOrder[6] = {0, 1, 2, 3, 5, 255}; // unused
u8 g_BattlePrevLimitReadyMask = 0;
u8* g_BattleTargetCountSprites[2] = {s_TargetCountFrameSprites1, s_TargetCountFrameSprites2};
u8 g_BattleTargetCountHeights[2] = {34, 56};
u8* g_BattleCommandWindowSprites[4] = {s_CommandFrameSprites1, s_CommandFrameSprites2, s_CommandFrameSprites3,
                                       s_CommandFrameSprites4};
u8 g_BattleCommandWindowWidths[4] = {60, 96, 145, 184};
u8* g_BattleLimitWindowSprites[3] = {s_LimitFrameSprites1, s_LimitFrameSprites2, s_LimitFrameSprites3};
u8 g_BattleLimitWindowHeights[4] = {24, 40, 56, 90};
u8 g_BattleMenuPolyBuffers[2][0x3000];
u8 g_BattleWidgetState[NUM_WIDGETS];
s16 g_MenuTexturePageX; // set but never read, like the next one
s16 g_MenuTexturePageY;
SPRT g_TargetCursorSprts[1];
SPRT g_TargetCursorSaveSprts[4];
SPRT g_TargetCursorRestoreSprts[1];
u8 g_BattleWidgetLayer;
DRAWENV g_BattleWidgetDrawEnv;
u8* g_BattleBannerText;
MenuTable g_BattleMenuTables[NUM_PARTY][NUM_BATTLE_TABLES];
u8 g_BattleMenuOpenSoundPlayed;
s32 g_BattleMenuInputLocked;
s16 g_BattleTargetCountActive;
RECT g_BattleBannerTexWindows[3];
s16 g_BattleMenuListIndex;
s16 g_TargetCursorIcon;
s32 g_TargetCursorSavedX;
s32 g_TargetCursorSavedY;
s16 g_BattleLimitCursorHidden;
s32 g_BattleManipulatedEnemy;
s16 g_BattleTargetStatusKind;
s16 g_BattleLimitCount;
u8 g_BattleMenuFlag; // only cleared
BattleSpriteCursor g_BattleFrameSpriteCursor;
BattleManipulateAttack g_BattleManipulateAttacks[256]; // nothing fills it in
BattleSpriteCursor g_BattleBannerSpriteCursor;

// The tile that fades the menu with the rest of the screen, and the hand next to the selected entry.
void BattleMenuDrawFadeAndCursor(u_long* ot) {
    if (g_BattleScreenFadeActive) {
        setTile(g_BattlePolyPtr.tile);
        SetSemiTrans(g_BattlePolyPtr.tile, 1);
        g_BattlePolyPtr.tile->x0 = 0;
        g_BattlePolyPtr.tile->y0 = 0;
        g_BattlePolyPtr.tile->w = BATTLE_SCREEN_WIDTH;
        g_BattlePolyPtr.tile->h = BATTLE_MENU_HEIGHT;
        g_BattlePolyPtr.tile->r0 = g_BattleScreenFadeR;
        g_BattlePolyPtr.tile->g0 = g_BattleScreenFadeG;
        g_BattlePolyPtr.tile->b0 = g_BattleScreenFadeB;
        AddPrim(&ot[OT_OVERLAY], g_BattlePolyPtr.tile++);
        SetDefDrawEnv(&g_BattleWidgetDrawEnv, 0, BATTLE_MENU_Y(g_DbIndex), BATTLE_SCREEN_WIDTH, BATTLE_MENU_HEIGHT);
        g_BattleWidgetDrawEnv.dfe = 1;
        g_BattleWidgetDrawEnv.isbg = 0;
        g_BattleWidgetDrawEnv.tpage = MENU_TPAGE(2);
        SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
        AddPrim(&ot[OT_OVERLAY], g_BattlePolyPtr.dr_env);
        g_BattlePolyPtr.dr_env++;
    }
    switch (g_BattleMenuModalWidgetId) {
    case WIDGET_COMMAND:
        if (g_BattleWidgetState[WIDGET_COMMAND] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuFrames[WIDGET_COMMAND].x +
                                   g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_COMMAND].column * 44 - 18;
        g_BattleHandCursorPos.vy = g_BattleMenuFrames[WIDGET_COMMAND].y +
                                   g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_COMMAND].row * 12 + 7;
        break;
    case WIDGET_LIMIT:
        if (g_BattleWidgetState[WIDGET_LIMIT] != WIDGET_STATE_OPEN || g_BattleLimitCursorHidden) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuFrames[WIDGET_LIMIT].x - 18;
        g_BattleHandCursorPos.vy = g_BattleMenuFrames[WIDGET_LIMIT].y +
                                   g_BattleMenuTables[g_BattleMenuLimitSlot][BATTLE_TABLE_LIMIT].row * 15 + 11;
        break;
    case WIDGET_CHANGE:
    case WIDGET_DEFEND: {
        u16 frameX;
        u16 frameY;

        frameX = g_BattleMenuFrames[g_BattleMenuModalWidgetId].x;
        frameY = g_BattleMenuFrames[g_BattleMenuModalWidgetId].y;
        g_BattleHandCursorPos.vx = frameX - 18;
        g_BattleHandCursorPos.vy = frameY + 8;
        break;
    }
    case WIDGET_ITEM:
        if (g_BattleWidgetState[WIDGET_ITEM] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM].column ? 155 : 0;
        g_BattleHandCursorPos.vy = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM].row * 16 + 16;
        break;
    case WIDGET_MAGIC:
        if (g_BattleWidgetState[WIDGET_MAGIC] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC].column * 78;
        g_BattleHandCursorPos.vy = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC].row * 16 + 16;
        break;
    case WIDGET_SUMMON:
        if (g_BattleWidgetState[WIDGET_SUMMON] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON].column ? 120 : 0;
        g_BattleHandCursorPos.vy = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON].row * 16 + 16;
        break;
    case WIDGET_ENEMY_SKILL:
        if (g_BattleWidgetState[WIDGET_ENEMY_SKILL] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].column ? 96 : 0;
        g_BattleHandCursorPos.vy = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].row * 16 + 16;
        break;
    case WIDGET_TARGET_COUNT: {
        s32 offset;

        if (g_BattleWidgetState[WIDGET_TARGET_COUNT] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuFrames[WIDGET_TARGET_COUNT].x - 18;
        offset = g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_TARGET_COUNT].row * 12 + 7;
        g_BattleHandCursorPos.vy = g_BattleMenuFrames[WIDGET_TARGET_COUNT].y + offset;
        break;
    }
    case WIDGET_MANIPULATE:
        if (g_BattleWidgetState[WIDGET_MANIPULATE] != WIDGET_STATE_OPEN) {
            return;
        }
        g_BattleHandCursorPos.vx = g_BattleMenuTables[0][BATTLE_TABLE_MANIPULATE].column ? 120 : 0;
        g_BattleHandCursorPos.vy = g_BattleMenuTables[0][BATTLE_TABLE_MANIPULATE].row * 16 + 16;
        break;
    case WIDGET_STATUS:
    default:
        return;
    }
    if (!(g_Pad0Keys & PAD_SQUARE)) {
        setSprt(g_BattlePolyPtr.sprt);
        SetSemiTrans(g_BattlePolyPtr.sprt, 1);
        SetShadeTex(g_BattlePolyPtr.sprt, 1);
        g_BattlePolyPtr.sprt->x0 = g_BattleHandCursorPos.vx;
        g_BattlePolyPtr.sprt->y0 = g_BattleHandCursorPos.vy;
        g_BattlePolyPtr.sprt->u0 = 224;
        g_BattlePolyPtr.sprt->v0 = 8;
        g_BattlePolyPtr.sprt->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + 1);
        g_BattlePolyPtr.sprt->w = TARGET_CURSOR_WIDTH;
        g_BattlePolyPtr.sprt->h = TARGET_CURSOR_HEIGHT;
        AddPrim(&ot[OT_OVERLAY], g_BattlePolyPtr.sprt);
        g_BattlePolyPtr.sprt++;
        SetDefDrawEnv(&g_BattleWidgetDrawEnv, 0, BATTLE_MENU_Y(g_DbIndex), BATTLE_SCREEN_WIDTH, BATTLE_MENU_HEIGHT);
        g_BattleWidgetDrawEnv.dfe = 1;
        g_BattleWidgetDrawEnv.isbg = 0;
        g_BattleWidgetDrawEnv.tpage = MENU_TPAGE(2);
        SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
        AddPrim(&ot[OT_OVERLAY], g_BattlePolyPtr.dr_env);
        g_BattlePolyPtr.dr_env++;
    }
}

// Clips to the inside of a list window, so a scrolling list doesn't draw over its frame.
void BattleMenuSetListClip(u_long* ot, s16 id) {
    s32 offsetY;
    s32 y;

    SetDefDrawEnv(&g_BattleWidgetDrawEnv, g_BattleMenuFrames[id].x, g_BattleMenuFrames[id].y + BATTLE_MENU_Y(g_DbIndex),
                  g_BattleMenuFrames[id].w, g_BattleMenuFrames[id].h);
    g_BattleWidgetDrawEnv.isbg = 0;
    g_BattleWidgetDrawEnv.dfe = 1;
    g_BattleWidgetDrawEnv.clip.x = g_BattleMenuFrames[id].offsetX + g_BattleMenuFrames[id].x;
    offsetY = g_BattleMenuFrames[id].offsetY;
    y = g_BattleMenuFrames[id].y;
    g_BattleWidgetDrawEnv.clip.y =
        g_DbIndex == 0 ? y + offsetY + BATTLE_MENU_Y(0) + 3 : offsetY + y + BATTLE_MENU_Y(1) + 3;
    g_BattleWidgetDrawEnv.clip.w = g_BattleMenuFrames[id].curW;
    g_BattleWidgetDrawEnv.clip.h = g_BattleMenuFrames[id].curH - 5;
    g_BattleWidgetDrawEnv.tpage = MENU_TPAGE(2);
    SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
    AddPrim(ot, g_BattlePolyPtr.dr_env);
    g_BattlePolyPtr.dr_env++;
}

s16 BattleMenuWidgetGetState(s16 id) { return g_BattleWidgetState[id]; }

// x or y of -1 leaves the widget where it was
void BattleMenuWidgetOpen(s16 x, s16 y, s16 id) {
    g_BattleWidgetState[id] = WIDGET_STATE_OPENING;
    if (x != -1 && y != -1) {
        g_BattleMenuFrames[id].x = x;
        g_BattleMenuFrames[id].y = y;
    }
    g_BattleMenuFrames[id].curH = g_BattleMenuFrames[id].curW = 1;
    g_BattleMenuFrames[id].offsetX = g_BattleMenuFrames[id].w / 2;
    g_BattleMenuFrames[id].offsetY = g_BattleMenuFrames[id].h / 2;
    g_BattleMenuWidgetInit[id]();
}

static void BattleMenuWidgetClose(s16 id) { g_BattleWidgetState[id] = WIDGET_STATE_CLOSING; }

void BattleTargetCursorReset(void) {
    g_TargetCursorDrawn = 0;
    g_TargetCursorSavedX = -256;
    g_TargetCursorSavedY = -256;
}

// The cursor itself. It is clipped to the scene: from line 8 of the frame buffer down to the menu strip.
static void BattleTargetCursorQueueSprite(OT_TYPE* ot, s16 x, s16 y) {
    setSprt(&g_TargetCursorSprts[0]);
    SetSemiTrans(&g_TargetCursorSprts[0], 1);
    SetShadeTex(&g_TargetCursorSprts[0], 1);
    g_TargetCursorSprts[0].x0 = x;
    g_TargetCursorSprts[0].y0 = y;
    if (g_TargetCursorIcon != 0) {
        if (g_TargetCursorIcon == 2) {
            g_TargetCursorSprts[0].u0 = 40;
            g_TargetCursorSprts[0].v0 = 16;
            g_TargetCursorSprts[0].clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + TEXT_WHITE);
        } else {
            g_TargetCursorSprts[0].u0 = 224;
            g_TargetCursorSprts[0].v0 = 8;
            g_TargetCursorSprts[0].clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + 1);
        }
    } else {
        g_TargetCursorSprts[0].u0 = 200;
        g_TargetCursorSprts[0].v0 = 8;
        g_TargetCursorSprts[0].clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + 1);
    }
    g_TargetCursorSprts[0].w = TARGET_CURSOR_WIDTH;
    g_TargetCursorSprts[0].h = TARGET_CURSOR_HEIGHT;
    AddPrim(ot, &g_TargetCursorSprts[0]);
    SetDefDrawEnv(&g_BattleWidgetDrawEnv, 0, g_DbIndex ? 0 : 240, BATTLE_SCREEN_WIDTH, BATTLE_VIEW_HEIGHT);
    g_BattleWidgetDrawEnv.clip.y += 8;
    g_BattleWidgetDrawEnv.clip.h -= 8;
    g_BattleWidgetDrawEnv.isbg = 0;
    g_BattleWidgetDrawEnv.dfe = 1;
    g_BattleWidgetDrawEnv.tpage = MENU_TPAGE(2);
    SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
    AddPrim(ot, g_BattlePolyPtr.dr_env);
    g_BattlePolyPtr.dr_env++;
}

// Copies what is under the cursor into the (hidden) menu strip of the other buffer. The picture is used
// as a texture, so a cursor over the seam between two texture pages takes two sprites.
static void BattleTargetCursorSaveBackground(OT_TYPE* ot, s16 x, s16 y) {
    s16 pageX;
    s16 pageY;

    if (g_DbIndex != 0) {
        if (x > 256 - TARGET_CURSOR_WIDTH && x < 256) {
            setSprt(&g_TargetCursorSaveSprts[0]);
            SetShadeTex(&g_TargetCursorSaveSprts[0], 1);
            g_TargetCursorSaveSprts[0].x0 = 256 - x;
            g_TargetCursorSaveSprts[0].y0 = 0;
            g_TargetCursorSaveSprts[0].u0 = 0;
            g_TargetCursorSaveSprts[0].v0 = y;
            g_TargetCursorSaveSprts[0].w = x - (256 - TARGET_CURSOR_WIDTH);
            g_TargetCursorSaveSprts[0].h = TARGET_CURSOR_HEIGHT;
            AddPrim(ot, &g_TargetCursorSaveSprts[0]);
            SetDefDrawEnv(&g_BattleWidgetDrawEnv, 2, 240 + BATTLE_VIEW_HEIGHT, TARGET_CURSOR_WIDTH,
                          TARGET_CURSOR_HEIGHT);
            g_BattleWidgetDrawEnv.isbg = 0;
            g_BattleWidgetDrawEnv.dfe = 1;
            g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, 256, 0);
            SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
            AddPrim(ot, g_BattlePolyPtr.dr_env);
            g_BattlePolyPtr.dr_env++;
            setSprt(&g_TargetCursorSaveSprts[1]);
            SetShadeTex(&g_TargetCursorSaveSprts[1], 1);
            g_TargetCursorSaveSprts[1].x0 = 0;
            g_TargetCursorSaveSprts[1].y0 = 0;
            g_TargetCursorSaveSprts[1].u0 = x;
            g_TargetCursorSaveSprts[1].v0 = y;
            g_TargetCursorSaveSprts[1].w = 256 - x;
            g_TargetCursorSaveSprts[1].h = TARGET_CURSOR_HEIGHT;
            AddPrim(ot, &g_TargetCursorSaveSprts[1]);
            SetDefDrawEnv(&g_BattleWidgetDrawEnv, 2, 240 + BATTLE_VIEW_HEIGHT, TARGET_CURSOR_WIDTH,
                          TARGET_CURSOR_HEIGHT);
            g_BattleWidgetDrawEnv.isbg = 1;
            g_BattleWidgetDrawEnv.dfe = 1;
            g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, 0, 0);
            SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
            AddPrim(ot, g_BattlePolyPtr.dr_env);
            g_BattlePolyPtr.dr_env++;
        } else {
            pageX = x & 0x100;
            pageY = (g_DbIndex == 0) << 8;
            setSprt(&g_TargetCursorSaveSprts[0]);
            SetShadeTex(&g_TargetCursorSaveSprts[0], 1);
            g_TargetCursorSaveSprts[0].x0 = 0;
            g_TargetCursorSaveSprts[0].y0 = 0;
            g_TargetCursorSaveSprts[0].u0 = x;
            g_TargetCursorSaveSprts[0].v0 = y - (g_DbIndex == 0 ? 16 : 0);
            g_TargetCursorSaveSprts[0].w = TARGET_CURSOR_WIDTH;
            g_TargetCursorSaveSprts[0].h = TARGET_CURSOR_HEIGHT;
            AddPrim(ot, &g_TargetCursorSaveSprts[0]);
            SetDefDrawEnv(&g_BattleWidgetDrawEnv, 2, g_DbIndex != 0 ? 240 + BATTLE_VIEW_HEIGHT : BATTLE_VIEW_HEIGHT,
                          TARGET_CURSOR_WIDTH, TARGET_CURSOR_HEIGHT);
            g_BattleWidgetDrawEnv.isbg = 1;
            g_BattleWidgetDrawEnv.dfe = 1;
            g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, pageX, pageY);
            SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
            AddPrim(ot, g_BattlePolyPtr.dr_env);
            g_BattlePolyPtr.dr_env++;
        }
    } else {
        if (x > 256 - TARGET_CURSOR_WIDTH && x < 256) {
            setSprt(&g_TargetCursorSaveSprts[0]);
            SetShadeTex(&g_TargetCursorSaveSprts[0], 1);
            g_TargetCursorSaveSprts[0].x0 = 256 - x;
            g_TargetCursorSaveSprts[0].y0 = 0;
            g_TargetCursorSaveSprts[0].u0 = 0;
            g_TargetCursorSaveSprts[0].v0 = y - 16;
            g_TargetCursorSaveSprts[0].w = x - (256 - TARGET_CURSOR_WIDTH);
            g_TargetCursorSaveSprts[0].h = TARGET_CURSOR_HEIGHT;
            AddPrim(ot, &g_TargetCursorSaveSprts[0]);
            SetDefDrawEnv(&g_BattleWidgetDrawEnv, 2, BATTLE_VIEW_HEIGHT, TARGET_CURSOR_WIDTH, TARGET_CURSOR_HEIGHT);
            g_BattleWidgetDrawEnv.isbg = 0;
            g_BattleWidgetDrawEnv.dfe = 1;
            g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, 256, 256);
            SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
            AddPrim(ot, g_BattlePolyPtr.dr_env);
            g_BattlePolyPtr.dr_env++;
            setSprt(&g_TargetCursorSaveSprts[1]);
            SetShadeTex(&g_TargetCursorSaveSprts[1], 1);
            g_TargetCursorSaveSprts[1].x0 = 0;
            g_TargetCursorSaveSprts[1].y0 = 0;
            g_TargetCursorSaveSprts[1].u0 = x;
            g_TargetCursorSaveSprts[1].v0 = y - 16;
            g_TargetCursorSaveSprts[1].w = 256 - x;
            g_TargetCursorSaveSprts[1].h = TARGET_CURSOR_HEIGHT;
            AddPrim(ot, &g_TargetCursorSaveSprts[1]);
            SetDefDrawEnv(&g_BattleWidgetDrawEnv, 2, BATTLE_VIEW_HEIGHT, TARGET_CURSOR_WIDTH, TARGET_CURSOR_HEIGHT);
            g_BattleWidgetDrawEnv.isbg = 1;
            g_BattleWidgetDrawEnv.dfe = 1;
            g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, 0, 256);
            SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
            AddPrim(ot, g_BattlePolyPtr.dr_env);
            g_BattlePolyPtr.dr_env++;
        } else {
            setSprt(&g_TargetCursorSaveSprts[0]);
            SetShadeTex(&g_TargetCursorSaveSprts[0], 1);
            g_TargetCursorSaveSprts[0].x0 = 0;
            g_TargetCursorSaveSprts[0].y0 = 0;
            g_TargetCursorSaveSprts[0].u0 = x;
            g_TargetCursorSaveSprts[0].v0 = y - 16;
            g_TargetCursorSaveSprts[0].w = TARGET_CURSOR_WIDTH;
            g_TargetCursorSaveSprts[0].h = TARGET_CURSOR_HEIGHT;
            AddPrim(ot, &g_TargetCursorSaveSprts[0]);
            pageX = x & 0x100;
            SetDefDrawEnv(&g_BattleWidgetDrawEnv, 2, BATTLE_VIEW_HEIGHT, TARGET_CURSOR_WIDTH, TARGET_CURSOR_HEIGHT);
            g_BattleWidgetDrawEnv.isbg = 1;
            g_BattleWidgetDrawEnv.dfe = 1;
            g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, pageX, 256);
            SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
            AddPrim(ot, g_BattlePolyPtr.dr_env);
            g_BattlePolyPtr.dr_env++;
        }
    }
}

// With a prototype the callers would convert x and y, and the original does not.
static void BattleTargetCursorRestoreBackground(ot, x, y)
OT_TYPE* ot;
s16 x;
s16 y;
{
    setSprt(&g_TargetCursorRestoreSprts[0]);
    SetShadeTex(&g_TargetCursorRestoreSprts[0], 1);
    g_TargetCursorRestoreSprts[0].x0 = 0;
    g_TargetCursorRestoreSprts[0].y0 = 0;
    g_TargetCursorRestoreSprts[0].u0 = 2;
    g_TargetCursorRestoreSprts[0].v0 = g_DbIndex != 0 ? BATTLE_VIEW_HEIGHT - 16 : BATTLE_VIEW_HEIGHT;
    g_TargetCursorRestoreSprts[0].w = TARGET_CURSOR_WIDTH;
    g_TargetCursorRestoreSprts[0].h = TARGET_CURSOR_HEIGHT;
    AddPrim(ot, &g_TargetCursorRestoreSprts[0]);
    SetDefDrawEnv(&g_BattleWidgetDrawEnv, x, y + (g_DbIndex == 0 ? 240 : 0), TARGET_CURSOR_WIDTH, TARGET_CURSOR_HEIGHT);
    g_BattleWidgetDrawEnv.isbg = 1;
    g_BattleWidgetDrawEnv.dfe = 1;
    g_BattleWidgetDrawEnv.tpage = GetTPage(2, 0, 0, g_DbIndex != 0 ? 256 : 0);
    SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
    AddPrim(ot, g_BattlePolyPtr.dr_env);
    g_BattlePolyPtr.dr_env++;
}

#define CURSOR_ON_SCREEN(x, y)                                                                                         \
    (((x) >= 0 && (x) < BATTLE_SCREEN_WIDTH - TARGET_CURSOR_WIDTH) && ((y) >= 16 && (y) < BATTLE_VIEW_HEIGHT))

// Primitives are queued front to back: the old background goes back first, then the new one is saved,
// then the cursor is drawn.
static void BattleTargetCursorDraw(OT_TYPE* ot, s16 unit) {
    s32 pad[2]; // unused, like the offset
    SVECTOR offset = {0, 0, 0};
    s16 x;
    s16 y;

    if (g_BattleModels[unit].defaultRotY == 0) {
        x = g_BattleModelScreenPos[unit].x - TARGET_CURSOR_WIDTH;
        g_TargetCursorIcon = 1;
    } else {
        x = g_BattleModelScreenPos[unit].x;
        g_TargetCursorIcon = 0;
    }
    x &= ~1;
    y = g_BattleModelScreenPos[unit].y;
    y &= ~1;
    if (g_BattleMenuLocked != 0 || g_BattleTargetInvalid != 0) {
        x = 32;
        y = 134;
        if (g_BattleMenuFrameCount & 8) {
            g_TargetCursorIcon = 2;
        } else {
            g_TargetCursorIcon = 1;
        }
    }
    if (!g_TargetCursorDrawn) {
        if (CURSOR_ON_SCREEN(x, y)) {
            BattleTargetCursorQueueSprite(ot, x, y);
        }
        if (CURSOR_ON_SCREEN(x, y)) {
            BattleTargetCursorSaveBackground(ot, x, y);
        }
        g_TargetCursorSavedX = x;
        g_TargetCursorSavedY = y;
        g_TargetCursorDrawn = 1;
    } else {
        if (CURSOR_ON_SCREEN(x, y)) {
            BattleTargetCursorQueueSprite(ot, x, y);
        }
        if (CURSOR_ON_SCREEN(x, y)) {
            BattleTargetCursorSaveBackground(ot, x, y);
        }
        if (CURSOR_ON_SCREEN(g_TargetCursorSavedX, g_TargetCursorSavedY)) {
            BattleTargetCursorRestoreBackground(ot, g_TargetCursorSavedX, g_TargetCursorSavedY);
        }
        g_TargetCursorSavedX = x;
        g_TargetCursorSavedY = y;
    }
}

static void BattleTargetCursorDrawOnUnit(OT_TYPE* ot, s16 unit) { BattleTargetCursorDraw(ot, unit); }

void BattleMenuResetPrimBuffer(void) { g_BattlePolyPtr.poly = g_BattleMenuPolyBuffers[g_DbIndex]; }

// Bar with a gradient from its colour to light grey. While the value changes, a second bar behind it shows the
// other end of the change: green when it rises, red when it falls.
void BattleDrawHpMpBar(OT_TYPE* ot, MenuHpMpBar* bar) {
    s16 w;
    s16 len;
    s16 fill;
    u16 x;
    u16 y;
    u16 h;
    u8 r, g, b;

    w = bar->w;
    len = w * bar->barValue / bar->max;
    fill = w * bar->fillValue / bar->max;
    x = bar->x;
    y = bar->y;
    h = bar->h;
    SetPolyG4(g_BattlePolyPtr.polyg4);
    g_BattlePolyPtr.polyg4->x0 = x;
    g_BattlePolyPtr.polyg4->y0 = y;
    g_BattlePolyPtr.polyg4->x1 = x + len;
    g_BattlePolyPtr.polyg4->y1 = y;
    g_BattlePolyPtr.polyg4->x2 = x;
    g_BattlePolyPtr.polyg4->y2 = y + h;
    g_BattlePolyPtr.polyg4->x3 = x + len;
    g_BattlePolyPtr.polyg4->y3 = y + h;
    r = bar->r;
    g = bar->g;
    b = bar->b;
    g_BattlePolyPtr.polyg4->r0 = r;
    g_BattlePolyPtr.polyg4->g0 = g;
    g_BattlePolyPtr.polyg4->b0 = b;
    g_BattlePolyPtr.polyg4->r1 = 200;
    g_BattlePolyPtr.polyg4->g1 = 200;
    g_BattlePolyPtr.polyg4->b1 = 200;
    g_BattlePolyPtr.polyg4->r2 = r;
    g_BattlePolyPtr.polyg4->g2 = g;
    g_BattlePolyPtr.polyg4->b2 = b;
    g_BattlePolyPtr.polyg4->r3 = 200;
    g_BattlePolyPtr.polyg4->g3 = 200;
    g_BattlePolyPtr.polyg4->b3 = 200;
    AddPrim(ot, g_BattlePolyPtr.polyg4++);
    if (bar->barMode != 0) {
        if (bar->barMode == 1) {
            r = 0;
            g = 200;
            b = 80;
        } else {
            r = 200;
            g = 0;
            b = 0;
        }
        SetPolyG4(g_BattlePolyPtr.polyg4);
        g_BattlePolyPtr.polyg4->x0 = x;
        g_BattlePolyPtr.polyg4->y0 = y;
        g_BattlePolyPtr.polyg4->x1 = x + fill;
        g_BattlePolyPtr.polyg4->y1 = y;
        g_BattlePolyPtr.polyg4->x2 = x;
        g_BattlePolyPtr.polyg4->y2 = y + h;
        g_BattlePolyPtr.polyg4->x3 = x + fill;
        g_BattlePolyPtr.polyg4->y3 = y + h;
        g_BattlePolyPtr.polyg4->r0 = r;
        g_BattlePolyPtr.polyg4->g0 = g;
        g_BattlePolyPtr.polyg4->b0 = b;
        g_BattlePolyPtr.polyg4->r1 = r;
        g_BattlePolyPtr.polyg4->g1 = g;
        g_BattlePolyPtr.polyg4->b1 = b;
        g_BattlePolyPtr.polyg4->r2 = r;
        g_BattlePolyPtr.polyg4->g2 = g;
        g_BattlePolyPtr.polyg4->b2 = b;
        g_BattlePolyPtr.polyg4->r3 = r;
        g_BattlePolyPtr.polyg4->g3 = g;
        g_BattlePolyPtr.polyg4->b3 = b;
        AddPrim(ot, g_BattlePolyPtr.polyg4++);
    }
    SetPolyG4(g_BattlePolyPtr.polyg4);
    g_BattlePolyPtr.polyg4->x0 = x;
    g_BattlePolyPtr.polyg4->y0 = y;
    g_BattlePolyPtr.polyg4->x1 = x + w;
    g_BattlePolyPtr.polyg4->y1 = y;
    g_BattlePolyPtr.polyg4->x2 = x;
    g_BattlePolyPtr.polyg4->y2 = y + h + 1;
    g_BattlePolyPtr.polyg4->x3 = x + w;
    g_BattlePolyPtr.polyg4->y3 = y + h + 1;
    g_BattlePolyPtr.polyg4->r0 = 80;
    g_BattlePolyPtr.polyg4->g0 = 0;
    g_BattlePolyPtr.polyg4->b0 = 0;
    g_BattlePolyPtr.polyg4->r1 = 80;
    g_BattlePolyPtr.polyg4->g1 = 0;
    g_BattlePolyPtr.polyg4->b1 = 0;
    g_BattlePolyPtr.polyg4->r2 = 0;
    g_BattlePolyPtr.polyg4->g2 = 0;
    g_BattlePolyPtr.polyg4->b2 = 0;
    g_BattlePolyPtr.polyg4->r3 = 0;
    g_BattlePolyPtr.polyg4->g3 = 0;
    g_BattlePolyPtr.polyg4->b3 = 0;
    AddPrim(ot, g_BattlePolyPtr.polyg4++);
}

// The slider has four edges and a fill; behind it is the see-through track with its own frame.
void BattleDrawScrollbar(OT_TYPE* ot, MenuScrollbar* bar) {
    s16 len;
    s16 pos;
    s16 ratio;
    s32 percent;

    if (bar->totalRows > bar->track.h) {
        ratio = bar->totalRows * 100 / bar->track.h;
        len = bar->visibleRows / (bar->totalRows / bar->track.h);
        if (len <= 0) {
            len = 1;
        }
        pos = bar->topRow * 100 / ratio;
    } else {
        percent = bar->track.h * 100 / bar->totalRows;
        len = bar->visibleRows * percent / 100;
        pos = bar->topRow * percent / 100;
    }
    setLineF2(g_BattlePolyPtr.linef2);
    g_BattlePolyPtr.linef2->x0 = bar->track.x;
    g_BattlePolyPtr.linef2->y0 = pos + bar->track.y;
    g_BattlePolyPtr.linef2->x1 = bar->track.x + bar->track.w - 3;
    g_BattlePolyPtr.linef2->y1 = pos + bar->track.y;
    g_BattlePolyPtr.linef2->r0 = 240;
    g_BattlePolyPtr.linef2->g0 = 240;
    g_BattlePolyPtr.linef2->b0 = 240;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setLineF2(g_BattlePolyPtr.linef2);
    g_BattlePolyPtr.linef2->x0 = bar->track.x;
    g_BattlePolyPtr.linef2->y0 = len + (pos + bar->track.y);
    g_BattlePolyPtr.linef2->x1 = bar->track.x + bar->track.w - 2;
    g_BattlePolyPtr.linef2->y1 = len + (pos + bar->track.y);
    g_BattlePolyPtr.linef2->r0 = 80;
    g_BattlePolyPtr.linef2->g0 = 80;
    g_BattlePolyPtr.linef2->b0 = 80;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setLineF2(g_BattlePolyPtr.linef2);
    g_BattlePolyPtr.linef2->x0 = bar->track.x;
    g_BattlePolyPtr.linef2->y0 = pos + bar->track.y;
    g_BattlePolyPtr.linef2->x1 = bar->track.x;
    g_BattlePolyPtr.linef2->y1 = len + (pos + bar->track.y);
    g_BattlePolyPtr.linef2->r0 = 176;
    g_BattlePolyPtr.linef2->g0 = 176;
    g_BattlePolyPtr.linef2->b0 = 176;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setLineF2(g_BattlePolyPtr.linef2);
    g_BattlePolyPtr.linef2->x0 = bar->track.x + bar->track.w - 2;
    g_BattlePolyPtr.linef2->y0 = pos + bar->track.y;
    g_BattlePolyPtr.linef2->x1 = bar->track.x + bar->track.w - 2;
    g_BattlePolyPtr.linef2->y1 = len + (pos + bar->track.y);
    g_BattlePolyPtr.linef2->r0 = 112;
    g_BattlePolyPtr.linef2->g0 = 112;
    g_BattlePolyPtr.linef2->b0 = 112;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setTile(g_BattlePolyPtr.tile);
    g_BattlePolyPtr.tile->x0 = bar->track.x + 1;
    g_BattlePolyPtr.tile->y0 = pos + bar->track.y;
    g_BattlePolyPtr.tile->w = bar->track.w - 2;
    g_BattlePolyPtr.tile->h = len;
    g_BattlePolyPtr.tile->r0 = 160;
    g_BattlePolyPtr.tile->g0 = 160;
    g_BattlePolyPtr.tile->b0 = 160;
    AddPrim(ot, g_BattlePolyPtr.tile++);
    setLineF2(g_BattlePolyPtr.linef2);
    SetSemiTrans(g_BattlePolyPtr.linef2, 1);
    g_BattlePolyPtr.linef2->x0 = bar->track.x;
    g_BattlePolyPtr.linef2->y0 = bar->track.y;
    g_BattlePolyPtr.linef2->x1 = bar->track.x + bar->track.w - 1;
    g_BattlePolyPtr.linef2->y1 = bar->track.y;
    g_BattlePolyPtr.linef2->r0 = 16;
    g_BattlePolyPtr.linef2->g0 = 16;
    g_BattlePolyPtr.linef2->b0 = 16;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setLineF2(g_BattlePolyPtr.linef2);
    SetSemiTrans(g_BattlePolyPtr.linef2, 1);
    g_BattlePolyPtr.linef2->x0 = bar->track.x;
    g_BattlePolyPtr.linef2->y0 = bar->track.y + bar->track.h - 1;
    g_BattlePolyPtr.linef2->x1 = bar->track.x + bar->track.w - 1;
    g_BattlePolyPtr.linef2->y1 = bar->track.y + bar->track.h - 1;
    g_BattlePolyPtr.linef2->r0 = 112;
    g_BattlePolyPtr.linef2->g0 = 112;
    g_BattlePolyPtr.linef2->b0 = 112;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setLineF2(g_BattlePolyPtr.linef2);
    SetSemiTrans(g_BattlePolyPtr.linef2, 1);
    g_BattlePolyPtr.linef2->x0 = bar->track.x;
    g_BattlePolyPtr.linef2->y0 = bar->track.y;
    g_BattlePolyPtr.linef2->x1 = bar->track.x;
    g_BattlePolyPtr.linef2->y1 = bar->track.y + bar->track.h - 1;
    g_BattlePolyPtr.linef2->r0 = 32;
    g_BattlePolyPtr.linef2->g0 = 32;
    g_BattlePolyPtr.linef2->b0 = 32;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setLineF2(g_BattlePolyPtr.linef2);
    SetSemiTrans(g_BattlePolyPtr.linef2, 1);
    g_BattlePolyPtr.linef2->x0 = bar->track.x + bar->track.w - 1;
    g_BattlePolyPtr.linef2->y0 = bar->track.y;
    g_BattlePolyPtr.linef2->x1 = bar->track.x + bar->track.w - 1;
    g_BattlePolyPtr.linef2->y1 = bar->track.y + bar->track.h - 1;
    g_BattlePolyPtr.linef2->r0 = 112;
    g_BattlePolyPtr.linef2->g0 = 112;
    g_BattlePolyPtr.linef2->b0 = 112;
    AddPrim(ot, g_BattlePolyPtr.linef2++);
    setTile(g_BattlePolyPtr.tile);
    SetSemiTrans(g_BattlePolyPtr.tile, 1);
    g_BattlePolyPtr.tile->x0 = bar->track.x;
    g_BattlePolyPtr.tile->y0 = bar->track.y;
    g_BattlePolyPtr.tile->w = bar->track.w;
    g_BattlePolyPtr.tile->h = bar->track.h;
    g_BattlePolyPtr.tile->r0 = 80;
    g_BattlePolyPtr.tile->g0 = 80;
    g_BattlePolyPtr.tile->b0 = 80;
    AddPrim(ot, g_BattlePolyPtr.tile++);
    BattleSetDrawMode(ot, 0, 1, MENU_TPAGE(0), NULL);
}

// Bar with a highlight along its middle line
void BattleDrawProgressBar(OT_TYPE* ot, s16 x, s16 y, s16 w, s16 h, u8 r, u8 g, u8 b) {
    s16 middle;

    SetPolyG4(g_BattlePolyPtr.polyg4);
    SetSemiTrans(g_BattlePolyPtr.polyg4, 1);
    g_BattlePolyPtr.polyg4->x0 = x;
    g_BattlePolyPtr.polyg4->y0 = y;
    g_BattlePolyPtr.polyg4->x1 = x + w;
    g_BattlePolyPtr.polyg4->y1 = y;
    g_BattlePolyPtr.polyg4->x2 = x;
    g_BattlePolyPtr.polyg4->y2 = middle = y + h / 2;
    g_BattlePolyPtr.polyg4->x3 = x + w;
    g_BattlePolyPtr.polyg4->y3 = middle;
    g_BattlePolyPtr.polyg4->r0 = r;
    g_BattlePolyPtr.polyg4->g0 = g;
    g_BattlePolyPtr.polyg4->b0 = b;
    g_BattlePolyPtr.polyg4->r1 = r;
    g_BattlePolyPtr.polyg4->g1 = g;
    g_BattlePolyPtr.polyg4->b1 = b;
    g_BattlePolyPtr.polyg4->r2 = 128;
    g_BattlePolyPtr.polyg4->g2 = 128;
    g_BattlePolyPtr.polyg4->b2 = 128;
    g_BattlePolyPtr.polyg4->r3 = 128;
    g_BattlePolyPtr.polyg4->g3 = 128;
    g_BattlePolyPtr.polyg4->b3 = 128;
    AddPrim(ot, g_BattlePolyPtr.polyg4);
    g_BattlePolyPtr.polyg4++;
    SetPolyG4(g_BattlePolyPtr.polyg4);
    SetSemiTrans(g_BattlePolyPtr.polyg4, 1);
    g_BattlePolyPtr.polyg4->x0 = x;
    g_BattlePolyPtr.polyg4->y0 = middle;
    g_BattlePolyPtr.polyg4->x1 = x + w;
    g_BattlePolyPtr.polyg4->y1 = middle;
    g_BattlePolyPtr.polyg4->x2 = x;
    g_BattlePolyPtr.polyg4->y2 = y + h;
    g_BattlePolyPtr.polyg4->x3 = x + w;
    g_BattlePolyPtr.polyg4->y3 = y + h;
    g_BattlePolyPtr.polyg4->r0 = r;
    g_BattlePolyPtr.polyg4->g0 = g;
    g_BattlePolyPtr.polyg4->b0 = b;
    g_BattlePolyPtr.polyg4->r1 = r;
    g_BattlePolyPtr.polyg4->g1 = g;
    g_BattlePolyPtr.polyg4->b1 = b;
    g_BattlePolyPtr.polyg4->r2 = 0;
    g_BattlePolyPtr.polyg4->g2 = 0;
    g_BattlePolyPtr.polyg4->b2 = 0;
    g_BattlePolyPtr.polyg4->r3 = 0;
    g_BattlePolyPtr.polyg4->g3 = 0;
    g_BattlePolyPtr.polyg4->b3 = 0;
    AddPrim(ot, g_BattlePolyPtr.polyg4++);
}

// unused
void BattleDrawNoop(void) {}

void BattleDrawTexturedRect(OT_TYPE* ot, s16 x, s16 y, u8 u, u16 v, u16 w, u16 h, s32 clutRow) {
    setSprt(g_BattlePolyPtr.sprt);
    SetShadeTex(g_BattlePolyPtr.sprt, 1);
    g_BattlePolyPtr.sprt->x0 = x;
    g_BattlePolyPtr.sprt->y0 = y;
    g_BattlePolyPtr.sprt->u0 = u;
    g_BattlePolyPtr.sprt->v0 = v;
    g_BattlePolyPtr.sprt->w = w;
    g_BattlePolyPtr.sprt->h = h;
    g_BattlePolyPtr.sprt->clut = GetClut(MENU_CLUT_X, (s16)clutRow + MENU_CLUT_Y);
    AddPrim(ot, g_BattlePolyPtr.sprt++);
}

void BattleSetDrawMode(OT_TYPE* ot, s32 dfe, s32 dtd, s32 tpage, RECT* texWindow) {
    SetDrawMode(g_BattlePolyPtr.dr_mode, dfe, dtd, tpage, texWindow);
    AddPrim(ot, g_BattlePolyPtr.dr_mode);
    g_BattlePolyPtr.dr_mode++;
}

void BattleSetTextLength(u8 length) { g_BattleTextLength = length; }

void BattleDrawString(OT_TYPE* ot, s16 x, s16 y, u8* text, u8 color) {
    s16 i;
    s32 u;
    s32 v;
    s16 advance;
    u16 clut;
    u8 c;

    if (text != NULL) {
        for (i = 0; i < g_BattleTextLength; i++) {
            c = *text;
            if (c == TEXT_END) {
                break;
            }
            switch (c) {
            case TEXT_FONT_PAGE1:
                text++;
                u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE + FONT_PAGE_V;
                clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
                advance = g_FontWidths[*text + FONT_PAGE1_GLYPHS];
                break;
            case TEXT_FONT_PAGE2:
                text++;
                u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                clut = GetClut(MENU_CLUT_X + 16, color + FONT_CLUT_Y);
                advance = g_FontWidths[*text + FONT_PAGE2_GLYPHS];
                break;
            case TEXT_FONT_PAGE3:
                text++;
                u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE + FONT_PAGE_V;
                clut = GetClut(MENU_CLUT_X + 16, color + FONT_CLUT_Y);
                advance = g_FontWidths[*text + FONT_PAGE3_GLYPHS];
                break;
            case TEXT_FONT_PAGE4:
                text++;
                u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
                advance = g_FontWidths[*text + FONT_PAGE4_GLYPHS];
                break;
            case TEXT_FONT_PAGE5:
                text++;
                u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                clut = GetClut(MENU_CLUT_X + 16, color + FONT_CLUT_Y);
                advance = g_FontWidths[*text + FONT_PAGE5_GLYPHS];
                break;
            default:
                u = c % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                v = c / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
                clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
                if (*text == GLYPH_SPACE) {
                    advance = g_FontWidths[GLYPH_SPACE_WIDTH];
                } else {
                    advance = g_FontWidths[*text];
                }
                break;
            }
            setSprt(g_BattlePolyPtr.sprt);
            SetShadeTex(g_BattlePolyPtr.sprt, 1);
            g_BattlePolyPtr.sprt->x0 = x;
            g_BattlePolyPtr.sprt->y0 = y;
            g_BattlePolyPtr.sprt->u0 = u;
            g_BattlePolyPtr.sprt->v0 = v;
            g_BattlePolyPtr.sprt->w = FONT_GLYPH_SIZE;
            g_BattlePolyPtr.sprt->h = FONT_GLYPH_SIZE;
            g_BattlePolyPtr.sprt->clut = clut;
            AddPrim(ot, g_BattlePolyPtr.sprt++);
            text++;
            x += advance;
        }
        SetDrawMode(g_BattlePolyPtr.dr_mode, 0, 1, FONT_TPAGE(FONT_TPAGE_X), NULL);
        AddPrim(ot, g_BattlePolyPtr.dr_mode);
        g_BattlePolyPtr.dr_mode++;
    }
}

// Kana with a voicing mark share the picture of the plain kana; the mark is a sprite of its own above it.
void BattleDraw8widthFont(OT_TYPE* ot, s16 x, s16 y, u8* text, u8 clutRow) {
    s16 i;
    u32 c;
    s32 u;
    s32 v;

    if (text == NULL) {
        return;
    }
    for (i = 0; i < g_BattleTextLength; i++) {
        c = *text;
        if (c == TEXT_END) {
            break;
        }
        if (c < CHAR_FIRST_HALF_VOICED) {
            setSprt8(g_BattlePolyPtr.sprt8);
            SetShadeTex(g_BattlePolyPtr.sprt8, 1);
            g_BattlePolyPtr.sprt8->x0 = x;
            g_BattlePolyPtr.sprt8->y0 = y - 8;
            g_BattlePolyPtr.sprt8->u0 = 136;
            g_BattlePolyPtr.sprt8->v0 = 152;
            g_BattlePolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, clutRow + MENU_CLUT_Y);
            AddPrim(ot, g_BattlePolyPtr.sprt8++);
            u = ((*text + 0x40) & 0xF) * 8 | 0x80;
            v = ((*text + 0x40) >> 4) * 8 + 0x80;
        } else if (*text >= 0xB4 && *text < 0xCE) { // the same as the last case
            u = (*text & 0xF) * 8 | 0x80;
            v = (c >> 4) * 8 | 0x80;
        } else if (*text >= CHAR_FIRST_HALF_VOICED && *text < CHAR_FIRST_UNVOICED) {
            setSprt8(g_BattlePolyPtr.sprt8);
            SetShadeTex(g_BattlePolyPtr.sprt8, 1);
            g_BattlePolyPtr.sprt8->x0 = x;
            g_BattlePolyPtr.sprt8->y0 = y - 8;
            g_BattlePolyPtr.sprt8->u0 = 144;
            g_BattlePolyPtr.sprt8->v0 = 152;
            g_BattlePolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, clutRow + MENU_CLUT_Y);
            AddPrim(ot, g_BattlePolyPtr.sprt8++);
            u = ((*text + 0x17) & 0xF) * 8 | 0x80;
            v = ((*text + 0x17) >> 4) * 8 + 0x80;
        } else {
            u = (*text & 0xF) * 8 | 0x80;
            v = (c >> 4) * 8 | 0x80;
        }
        setSprt8(g_BattlePolyPtr.sprt8);
        SetShadeTex(g_BattlePolyPtr.sprt8, 1);
        g_BattlePolyPtr.sprt8->x0 = x;
        g_BattlePolyPtr.sprt8->y0 = y;
        g_BattlePolyPtr.sprt8->u0 = u;
        g_BattlePolyPtr.sprt8->v0 = v;
        text++;
        g_BattlePolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, clutRow + MENU_CLUT_Y);
        x += 8;
        AddPrim(ot, g_BattlePolyPtr.sprt8++);
    }
}

// unused
static void BattleMenuClearBusy(void) { g_BattleMenuBusy = 0; }

// Window with the name of an action, a message, or help for the selected entry.
// The scene's OT is used, so this packs its primitives into the scene's buffer.
void BattleBannerDraw(OT_TYPE* ot, s16 id, u8 command, u8 actionId, s32 unused) {
    u8 buffer[256]; // unused, but the original has room for it on the stack
    s32 x;
    s32 y;
    s16 i;
    s16 color;
    u8* text;
    u8* start;
    s16 w; // at first the number of characters at most
    s16 pos;
    s16 h;
    s16 textY;
    s16 count;
    u8 u;
    s32 v;
    s16 advance;
    u16 clut;
    s32 topShade, bottomShade;

    color = TEXT_WHITE;
    x = g_BattleMenuFrames[id].x;
    y = g_BattleMenuFrames[id].y;
    if (id != WIDGET_ACTION_NAME) {
        if (id == WIDGET_HELP) {
            text = g_BattleBannerText;
            w = 126;
        }
    } else {
        switch (command) {
        case CMD_NONE:
        case CMD_MAGIC:
            w = 8;
            text = SysKernGetString(STRING_MAGIC, actionId);
            break;
        case CMD_SUMMON:
            w = 10;
            text = SysKernGetString(STRING_SUMMON_ATTACK, actionId);
            break;
        case CMD_ITEM:
            w = 10;
            text = SysKernGetString(STRING_ITEM, actionId);
            break;
        case CMD_LIMIT:
            w = 16;
            text = SysKernGetString(STRING_LIMIT, actionId);
            break;
        case CMD_ENEMY_ATTACK:
            w = 16;
            text = SysKernGetString(STRING_ENEMY_ATTACK, actionId);
            break;
        default:
            w = 4;
            text = SysKernGetString(STRING_MAGIC, 0);
            break;
        }
    }
    pos = 0;
    start = text;
    for (i = 0; i < w; i++) {
        if (*text == TEXT_END) {
            break;
        }
        if (*text == TEXT_FONT_PAGE1) {
            text++;
            pos += g_FontWidths[*text + FONT_PAGE1_GLYPHS];
        } else if (*text == TEXT_FONT_PAGE2) {
            text++;
            pos += g_FontWidths[*text + FONT_PAGE2_GLYPHS];
        } else if (*text == TEXT_FONT_PAGE3) {
            text++;
            pos += g_FontWidths[*text + FONT_PAGE3_GLYPHS];
        } else if (*text == GLYPH_SPACE) {
            pos += g_FontWidths[GLYPH_SPACE_WIDTH];
        } else {
            pos += g_FontWidths[*text];
        }
        text++;
    }
    text = start;
    pos = g_BattleMenuFrames[id].w / 2 - pos / 2;
    textY = 10;
    for (i = 0; i < w; i++) {
        if (*text == TEXT_END) {
            break;
        }
        switch (*text) {
        case TEXT_FONT_PAGE1:
            text++;
            u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE + FONT_PAGE_V;
            clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
            advance = g_FontWidths[*text + FONT_PAGE1_GLYPHS];
            break;
        case TEXT_FONT_PAGE2:
            text++;
            u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            clut = GetClut(MENU_CLUT_X + 16, color + FONT_CLUT_Y);
            advance = g_FontWidths[*text + FONT_PAGE2_GLYPHS];
            break;
        case TEXT_FONT_PAGE3:
            text++;
            u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE + FONT_PAGE_V;
            clut = GetClut(MENU_CLUT_X + 16, color + FONT_CLUT_Y);
            advance = g_FontWidths[*text + FONT_PAGE3_GLYPHS];
            break;
        default:
            u = *text % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            v = *text / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
            if (*text == GLYPH_SPACE) {
                advance = g_FontWidths[GLYPH_SPACE_WIDTH];
            } else {
                advance = g_FontWidths[*text];
            }
            break;
        }
        text++;
        SetSprt((SPRT*)g_BattlePrim);
        SetShadeTex(g_BattlePrim, 1);
        ((SPRT*)g_BattlePrim)->x0 = pos + x;
        ((SPRT*)g_BattlePrim)->y0 = textY + y;
        ((SPRT*)g_BattlePrim)->u0 = u;
        ((SPRT*)g_BattlePrim)->v0 = v;
        ((SPRT*)g_BattlePrim)->w = FONT_GLYPH_SIZE;
        ((SPRT*)g_BattlePrim)->h = FONT_GLYPH_SIZE;
        ((SPRT*)g_BattlePrim)->clut = clut;
        AddPrim(ot, ((SPRT*)g_BattlePrim)++);
        pos += advance;
    }
    setRECT(&g_BattleBannerTexWindows[2], 0, 0, 256, 256);
    SetDrawMode((DR_MODE*)g_BattlePrim, 0, 1, FONT_TPAGE(FONT_TPAGE_X), &g_BattleBannerTexWindows[2]);
    AddPrim(ot, ((DR_MODE*)g_BattlePrim)++);
    g_BattleBannerSpriteCursor.b = g_BattleMenuFrames[id].sprites;
    count = *g_BattleBannerSpriteCursor.h++;
    for (i = 0; i < count; i++) {
        switch (*g_BattleBannerSpriteCursor.b++) {
        case FRAME_SPRITE_8:
            SetSprt8((SPRT_8*)g_BattlePrim);
            SetShadeTex(g_BattlePrim, 1);
            ((SPRT_8*)g_BattlePrim)->clut = GetClut(MENU_CLUT_X, *g_BattleBannerSpriteCursor.b++ + MENU_CLUT_Y);
            ((SPRT_8*)g_BattlePrim)->u0 = *g_BattleBannerSpriteCursor.b++;
            ((SPRT_8*)g_BattlePrim)->v0 = *g_BattleBannerSpriteCursor.b++;
            ((SPRT_8*)g_BattlePrim)->x0 = x + *g_BattleBannerSpriteCursor.h++;
            ((SPRT_8*)g_BattlePrim)->y0 = y + *g_BattleBannerSpriteCursor.h++;
            AddPrim(ot, ((SPRT_8*)g_BattlePrim)++);
            break;
        case FRAME_SPRITE_16:
            SetSprt16((SPRT_16*)g_BattlePrim);
            SetShadeTex(g_BattlePrim, 1);
            ((SPRT_16*)g_BattlePrim)->clut = GetClut(MENU_CLUT_X, *g_BattleBannerSpriteCursor.b++ + MENU_CLUT_Y);
            ((SPRT_16*)g_BattlePrim)->u0 = *g_BattleBannerSpriteCursor.b++;
            ((SPRT_16*)g_BattlePrim)->v0 = *g_BattleBannerSpriteCursor.b++;
            ((SPRT_16*)g_BattlePrim)->x0 = x + *g_BattleBannerSpriteCursor.h++;
            ((SPRT_16*)g_BattlePrim)->y0 = y + *g_BattleBannerSpriteCursor.h++;
            AddPrim(ot, ((SPRT_16*)g_BattlePrim)++);
            break;
        case FRAME_SPRITE_ANY:
            SetSprt((SPRT*)g_BattlePrim);
            SetShadeTex(g_BattlePrim, 1);
            ((SPRT*)g_BattlePrim)->clut = GetClut(MENU_CLUT_X, *g_BattleBannerSpriteCursor.b++ + MENU_CLUT_Y);
            ((SPRT*)g_BattlePrim)->u0 = *g_BattleBannerSpriteCursor.b++;
            ((SPRT*)g_BattlePrim)->v0 = *g_BattleBannerSpriteCursor.b++;
            ((SPRT*)g_BattlePrim)->x0 = x + *g_BattleBannerSpriteCursor.h++;
            ((SPRT*)g_BattlePrim)->y0 = y + *g_BattleBannerSpriteCursor.h++;
            ((SPRT*)g_BattlePrim)->w = *g_BattleBannerSpriteCursor.h++;
            ((SPRT*)g_BattlePrim)->h = *g_BattleBannerSpriteCursor.h++;
            AddPrim(ot, ((SPRT*)g_BattlePrim)++);
            break;
        }
        setRECT(&g_BattleBannerTexWindows[1], 0, 0, 256, 256);
        SetDrawMode((DR_MODE*)g_BattlePrim, 0, 1, MENU_TPAGE(1), &g_BattleBannerTexWindows[1]);
        AddPrim(ot, ((DR_MODE*)g_BattlePrim)++);
    }
    w = g_BattleMenuFrames[id].w - 5;
    h = g_BattleMenuFrames[id].h - 6;
    if (g_BattleLimitMessageActive || command == CMD_LIMIT ||
        (g_BattleMenuModalWidgetId == WIDGET_LIMIT && id == WIDGET_HELP)) {
        SetTile((TILE*)g_BattlePrim);
        SetSemiTrans(g_BattlePrim, 1);
        ((TILE*)g_BattlePrim)->x0 = x + 3;
        ((TILE*)g_BattlePrim)->y0 = y + 3;
        ((TILE*)g_BattlePrim)->w = g_BattleMenuFrames[id].w - 6;
        ((TILE*)g_BattlePrim)->h = g_BattleMenuFrames[id].h - 6;
        ((TILE*)g_BattlePrim)->r0 = 112;
        ((TILE*)g_BattlePrim)->g0 = 0;
        ((TILE*)g_BattlePrim)->b0 = 0;
        AddPrim(ot, ((TILE*)g_BattlePrim)++);
        setRECT(&g_BattleBannerTexWindows[1], 0, 0, 256, 256);
        SetDrawMode((DR_MODE*)g_BattlePrim, 0, 1, MENU_TPAGE(1), &g_BattleBannerTexWindows[1]);
        AddPrim(ot, ((DR_MODE*)g_BattlePrim)++);
    }
    setRECT(&g_BattleBannerTexWindows[1], 0, 0, 256, 256);
    SetDrawMode((DR_MODE*)g_BattlePrim, 0, 1, MENU_TPAGE(1), &g_BattleBannerTexWindows[1]);
    AddPrim(ot, ((DR_MODE*)g_BattlePrim)++);
    if (w < 224) {
        SetPolyGT4((POLY_GT4*)g_BattlePrim);
        SetSemiTrans(g_BattlePrim, 1);
        ((POLY_GT4*)g_BattlePrim)->x0 = x + 3;
        ((POLY_GT4*)g_BattlePrim)->y0 = y + 3;
        ((POLY_GT4*)g_BattlePrim)->x1 = x + w + 3;
        ((POLY_GT4*)g_BattlePrim)->y1 = y + 3;
        ((POLY_GT4*)g_BattlePrim)->x2 = x + 3;
        ((POLY_GT4*)g_BattlePrim)->y2 = y + h + 3;
        ((POLY_GT4*)g_BattlePrim)->x3 = x + w + 3;
        ((POLY_GT4*)g_BattlePrim)->y3 = y + h + 3;
        ((POLY_GT4*)g_BattlePrim)->u0 = 0;
        ((POLY_GT4*)g_BattlePrim)->v0 = 0;
        ((POLY_GT4*)g_BattlePrim)->u1 = w;
        ((POLY_GT4*)g_BattlePrim)->v1 = 0;
        ((POLY_GT4*)g_BattlePrim)->u2 = 0;
        ((POLY_GT4*)g_BattlePrim)->v2 = h;
        ((POLY_GT4*)g_BattlePrim)->u3 = w;
        ((POLY_GT4*)g_BattlePrim)->v3 = h;
        ((POLY_GT4*)g_BattlePrim)->r0 = 255;
        ((POLY_GT4*)g_BattlePrim)->g0 = 255;
        ((POLY_GT4*)g_BattlePrim)->b0 = 255;
        ((POLY_GT4*)g_BattlePrim)->r1 = 191;
        ((POLY_GT4*)g_BattlePrim)->g1 = 191;
        ((POLY_GT4*)g_BattlePrim)->b1 = 191;
        ((POLY_GT4*)g_BattlePrim)->r2 = 127;
        ((POLY_GT4*)g_BattlePrim)->g2 = 127;
        ((POLY_GT4*)g_BattlePrim)->b2 = 127;
        ((POLY_GT4*)g_BattlePrim)->r3 = 63;
        ((POLY_GT4*)g_BattlePrim)->g3 = 63;
        ((POLY_GT4*)g_BattlePrim)->b3 = 63;
        ((POLY_GT4*)g_BattlePrim)->tpage = MENU_TPAGE(0);
        ((POLY_GT4*)g_BattlePrim)->clut = getClut(MENU_CLUT_X, MENU_CLUT_Y);
        AddPrim(ot, ((POLY_GT4*)g_BattlePrim)++);
    } else {
        // too wide for one texture page: two halves with the shades of the seam worked out
        topShade = 255 - 0x3800 / w;
        bottomShade = 128 - 0x3800 / w;
        SetPolyGT4((POLY_GT4*)g_BattlePrim);
        SetSemiTrans(g_BattlePrim, 1);
        ((POLY_GT4*)g_BattlePrim)->x0 = x + 3;
        ((POLY_GT4*)g_BattlePrim)->y0 = y + 3;
        ((POLY_GT4*)g_BattlePrim)->x1 = x + 227;
        ((POLY_GT4*)g_BattlePrim)->y1 = y + 3;
        ((POLY_GT4*)g_BattlePrim)->x2 = x + 3;
        ((POLY_GT4*)g_BattlePrim)->y2 = y + 3 + h;
        ((POLY_GT4*)g_BattlePrim)->x3 = x + 227;
        ((POLY_GT4*)g_BattlePrim)->y3 = y + 3 + h;
        ((POLY_GT4*)g_BattlePrim)->u0 = 0;
        ((POLY_GT4*)g_BattlePrim)->v0 = 0;
        ((POLY_GT4*)g_BattlePrim)->u1 = 224;
        ((POLY_GT4*)g_BattlePrim)->v1 = 0;
        ((POLY_GT4*)g_BattlePrim)->u2 = 0;
        ((POLY_GT4*)g_BattlePrim)->v2 = h;
        ((POLY_GT4*)g_BattlePrim)->u3 = 224;
        ((POLY_GT4*)g_BattlePrim)->v3 = h;
        ((POLY_GT4*)g_BattlePrim)->r0 = 255;
        ((POLY_GT4*)g_BattlePrim)->g0 = 255;
        ((POLY_GT4*)g_BattlePrim)->b0 = 255;
        ((POLY_GT4*)g_BattlePrim)->r1 = topShade;
        ((POLY_GT4*)g_BattlePrim)->g1 = topShade;
        ((POLY_GT4*)g_BattlePrim)->b1 = topShade;
        ((POLY_GT4*)g_BattlePrim)->r2 = 128;
        ((POLY_GT4*)g_BattlePrim)->g2 = 128;
        ((POLY_GT4*)g_BattlePrim)->b2 = 128;
        ((POLY_GT4*)g_BattlePrim)->r3 = bottomShade;
        ((POLY_GT4*)g_BattlePrim)->g3 = bottomShade;
        ((POLY_GT4*)g_BattlePrim)->b3 = bottomShade;
        ((POLY_GT4*)g_BattlePrim)->tpage = MENU_TPAGE(0);
        ((POLY_GT4*)g_BattlePrim)->clut = getClut(MENU_CLUT_X, MENU_CLUT_Y);
        AddPrim(ot, ((POLY_GT4*)g_BattlePrim)++);
        SetPolyGT4((POLY_GT4*)g_BattlePrim);
        SetSemiTrans(g_BattlePrim, 1);
        ((POLY_GT4*)g_BattlePrim)->x0 = x + 227;
        ((POLY_GT4*)g_BattlePrim)->y0 = y + 3;
        ((POLY_GT4*)g_BattlePrim)->x1 = x + 3 + w;
        ((POLY_GT4*)g_BattlePrim)->y1 = y + 3;
        ((POLY_GT4*)g_BattlePrim)->x2 = x + 227;
        ((POLY_GT4*)g_BattlePrim)->y2 = y + 3 + h;
        ((POLY_GT4*)g_BattlePrim)->x3 = x + 3 + w;
        ((POLY_GT4*)g_BattlePrim)->y3 = y + 3 + h;
        ((POLY_GT4*)g_BattlePrim)->u0 = 0;
        ((POLY_GT4*)g_BattlePrim)->v0 = 0;
        ((POLY_GT4*)g_BattlePrim)->u1 = w + 32;
        ((POLY_GT4*)g_BattlePrim)->v1 = 0;
        ((POLY_GT4*)g_BattlePrim)->u2 = 0;
        ((POLY_GT4*)g_BattlePrim)->v2 = h;
        ((POLY_GT4*)g_BattlePrim)->u3 = w + 32;
        ((POLY_GT4*)g_BattlePrim)->v3 = h;
        ((POLY_GT4*)g_BattlePrim)->r0 = topShade;
        ((POLY_GT4*)g_BattlePrim)->g0 = topShade;
        ((POLY_GT4*)g_BattlePrim)->b0 = topShade;
        ((POLY_GT4*)g_BattlePrim)->r1 = 192;
        ((POLY_GT4*)g_BattlePrim)->g1 = 192;
        ((POLY_GT4*)g_BattlePrim)->b1 = 192;
        ((POLY_GT4*)g_BattlePrim)->r2 = bottomShade;
        ((POLY_GT4*)g_BattlePrim)->g2 = bottomShade;
        ((POLY_GT4*)g_BattlePrim)->b2 = bottomShade;
        ((POLY_GT4*)g_BattlePrim)->r3 = 64;
        ((POLY_GT4*)g_BattlePrim)->g3 = 64;
        ((POLY_GT4*)g_BattlePrim)->b3 = 64;
        ((POLY_GT4*)g_BattlePrim)->tpage = MENU_TPAGE(0);
        ((POLY_GT4*)g_BattlePrim)->clut = getClut(MENU_CLUT_X, MENU_CLUT_Y);
        AddPrim(ot, ((POLY_GT4*)g_BattlePrim)++);
    }
    setRECT(&g_BattleBannerTexWindows[0], 96, 224, 32, 32); // window background tile
    SetDrawMode((DR_MODE*)g_BattlePrim, 0, 1, MENU_TPAGE(0), &g_BattleBannerTexWindows[0]);
    AddPrim(ot, ((DR_MODE*)g_BattlePrim)++);
}

// Leading zeroes are left out; the last digit is always drawn.
void BattleDrawDigitsWithoutLeadingZeroes(OT_TYPE* ot, s16 x, s16 y, s32 value, u8 digits, u8 clutRow) {
    s32 divisor = 1;
    s16 leading = 1;
    s16 i;
    s32 digit;
    s32 rest;

    for (i = 1; i < digits; i++) {
        divisor *= 10;
    }
    rest = value;
    for (i = 1; i < digits; i++) {
        setSprt(g_BattlePolyPtr.sprt);
        SetShadeTex(g_BattlePolyPtr.sprt, 1);
        digit = rest / divisor;
        g_BattlePolyPtr.sprt->x0 = x + (i - 1) * 7;
        g_BattlePolyPtr.sprt->y0 = y;
        g_BattlePolyPtr.sprt->u0 = digit * 8 + 136;
        g_BattlePolyPtr.sprt->v0 = 0;
        g_BattlePolyPtr.sprt->w = 7;
        g_BattlePolyPtr.sprt->h = 8;
        g_BattlePolyPtr.sprt->clut = GetClut(MENU_CLUT_X, clutRow + MENU_CLUT_Y);
        if (!leading || digit != 0) {
            leading = 0;
            AddPrim(ot, g_BattlePolyPtr.sprt);
            g_BattlePolyPtr.sprt++;
        }
        rest %= divisor;
        divisor /= 10;
    }
    setSprt(g_BattlePolyPtr.sprt);
    SetShadeTex(g_BattlePolyPtr.sprt, 1);
    g_BattlePolyPtr.sprt->x0 = x + (digits - 1) * 7;
    g_BattlePolyPtr.sprt->y0 = y;
    g_BattlePolyPtr.sprt->u0 = rest * 8 + 136;
    g_BattlePolyPtr.sprt->v0 = 0;
    g_BattlePolyPtr.sprt->w = 7;
    g_BattlePolyPtr.sprt->h = 8;
    g_BattlePolyPtr.sprt->clut = GetClut(MENU_CLUT_X, clutRow + MENU_CLUT_Y);
    AddPrim(ot, g_BattlePolyPtr.sprt);
    g_BattlePolyPtr.sprt++;
}

// unused
static void BattleMenuDrawFrameShade(OT_TYPE* ot, s16 id) {
    SetPolyF4(g_BattlePolyPtr.polyf4);
    SetSemiTrans(g_BattlePolyPtr.polyf4, 1);
    g_BattlePolyPtr.polyf4->x0 = 0;
    g_BattlePolyPtr.polyf4->y0 = 0;
    g_BattlePolyPtr.polyf4->x1 = g_BattleMenuFrames[id].w;
    g_BattlePolyPtr.polyf4->y1 = 0;
    g_BattlePolyPtr.polyf4->x2 = 0;
    g_BattlePolyPtr.polyf4->y2 = g_BattleMenuFrames[id].h;
    g_BattlePolyPtr.polyf4->x3 = g_BattleMenuFrames[id].w;
    g_BattlePolyPtr.polyf4->y3 = g_BattleMenuFrames[id].h;
    g_BattlePolyPtr.polyf4->r0 = 32;
    g_BattlePolyPtr.polyf4->g0 = 32;
    g_BattlePolyPtr.polyf4->b0 = 32;
    AddPrim(ot, g_BattlePolyPtr.polyf4);
    g_BattlePolyPtr.polyf4++;
}

static void BattleBannerSetLimitReady(s16 charId) {
    g_BattleLimitMessageActive = 1;
    g_BattleLimitMessageCharId = charId;
    g_BattleLimitMessageFrames = 32;
}

// -1 takes the message away
void BattleBannerSetMessage(s16 stringId) {
    if (stringId == -1) {
        g_BattleBannerActive = 0;
        return;
    }
    g_BattleBannerActive = 1;
    g_BattleBannerMessageId = stringId;
}

// A full limit gauge goes before a message, and a message before help. Help is switched with Select.
void BattleBannerUpdate(OT_TYPE* ot) {
    u8 buffer[256]; // unused, but the original has room for it on the stack
    s32 id;
    ActiveCharacterData* units;
    MagicRecord* magic;
    u8* limitIds;

    if (g_BattleLimitMessageActive) {
        g_BattleBannerText =
            SysKernGetString(STRING_BATTLE_MESSAGE, g_BattleLimitMessageCharId + BATTLE_TEXT_LIMIT_READY);
        BattleBannerDraw(ot, WIDGET_HELP, 0, 0, 0);
        if (--g_BattleLimitMessageFrames == 0) {
            g_BattleLimitMessageActive = 0;
        }
        return;
    }
    if (g_BattleBannerActive) {
        g_BattleBannerText = SysKernGetString(STRING_BATTLE_MESSAGE, g_BattleBannerMessageId);
        BattleBannerDraw(ot, WIDGET_HELP, 0, 0, 0);
        return;
    }
    if (!g_BattleHelpEnabled) {
        return;
    }
    switch (g_BattleMenuModalWidgetId) {
    case WIDGET_COMMAND:
        units = g_ActiveCharacters;
        g_BattleBannerText = SysKernGetDescription(
            STRING_COMMAND,
            units[g_BattleMenuPartySlot]
                .commandMenu[g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_COMMAND].column * 4 +
                             g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_COMMAND].row]
                .id);
        break;
    // the texts of Change and Guard are in the kernel in the opposite order to their commands
    case WIDGET_CHANGE:
        if (g_BattleWidgetState[WIDGET_CHANGE] == WIDGET_STATE_OPEN) {
            g_BattleBannerText = SysKernGetDescription(STRING_COMMAND, CMD_DEFEND);
        }
        break;
    case WIDGET_DEFEND:
        if (g_BattleWidgetState[WIDGET_DEFEND] == WIDGET_STATE_OPEN) {
            g_BattleBannerText = SysKernGetDescription(STRING_COMMAND, CMD_CHANGE);
        }
        break;
    case WIDGET_ENEMY_SKILL:
        break;
    case WIDGET_ITEM:
        if (g_BattleWidgetState[WIDGET_ITEM] == WIDGET_STATE_OPEN) {
            id = g_BattleItemList[g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM].rowOffset * 2 +
                                  (g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM].row * 2 +
                                   g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM].column)]
                     .id;
            if (id != ITEM_NONE) {
                g_BattleBannerText = SysKernGetDescription(STRING_ITEM, id);
            } else {
                g_BattleBannerText = SysKernGetDescription(STRING_COMMAND, 0);
            }
        }
        break;
    case WIDGET_MAGIC:
        if (g_BattleWidgetState[WIDGET_MAGIC] == WIDGET_STATE_OPEN) {
            magic = g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic;
            g_BattleBannerText = SysKernGetDescription(
                STRING_MAGIC, magic[g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC].rowOffset * 3 +
                                    (g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC].row * 3 +
                                     g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC].column)]
                                  .id);
        }
        break;
    case WIDGET_SUMMON:
        if (g_BattleWidgetState[WIDGET_SUMMON] == WIDGET_STATE_OPEN) {
            magic = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[SUMMON_START];
            g_BattleBannerText = SysKernGetDescription(
                STRING_SUMMON, magic[g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON].rowOffset * 2 +
                                     (g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON].row * 2 +
                                      g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON].column)]
                                   .id);
        }
        break;
    case WIDGET_LIMIT:
        if (g_BattleWidgetState[WIDGET_LIMIT] == WIDGET_STATE_OPEN) {
            limitIds = g_ActiveCharacters[g_BattleMenuLimitSlot].limits.limitId;
            g_BattleBannerText = SysKernGetDescription(
                STRING_LIMIT, limitIds[g_BattleMenuTables[g_BattleMenuLimitSlot][BATTLE_TABLE_LIMIT].row]);
        }
        break;
    case WIDGET_TARGET_COUNT:
        if (g_BattleWidgetState[WIDGET_TARGET_COUNT] == WIDGET_STATE_OPEN) {
            switch (g_BattleTargetCountKind) {
            case TARGET_COUNT_ALL:
                g_BattleBannerText = SysKernGetString(
                    STRING_BATTLE_MESSAGE, g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_TARGET_COUNT].row == 0
                                               ? BATTLE_TEXT_CAST_ONCE_HELP
                                               : BATTLE_TEXT_CAST_ALL_HELP);
                break;
            case TARGET_COUNT_QUAD:
                g_BattleBannerText = SysKernGetString(
                    STRING_BATTLE_MESSAGE, g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_TARGET_COUNT].row == 0
                                               ? BATTLE_TEXT_CAST_ONCE_HELP
                                               : BATTLE_TEXT_CAST_QUAD_HELP);
                break;
            case TARGET_COUNT_ALL_QUAD:
                g_BattleBannerText =
                    SysKernGetString(STRING_BATTLE_MESSAGE,
                                     g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_TARGET_COUNT].row * 2 +
                                         BATTLE_TEXT_CAST_ONCE_HELP);
                break;
            }
        }
        break;
    case WIDGET_STATUS:
        if (g_BattleTargetCountActive == 1) {
            if (g_BattleTargetCursorUnit >= NUM_PARTY) {
                g_BattleBannerText = SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_ALL_ENEMIES);
            } else {
                g_BattleBannerText = SysKernGetString(STRING_BATTLE_MESSAGE, BATTLE_TEXT_ALL_ALLIES);
            }
        } else if (g_BattleTargetCursorUnit >= NUM_PARTY) {
            g_BattleBannerText = SysKernGetString(STRING_ENEMY, g_BattleTargetCursorUnit - NUM_PARTY);
        } else {
            g_BattleBannerText = Savemap.party[Savemap.partyID[g_BattleTargetCursorUnit]].name;
        }
        break;
    default:
        g_BattleBannerText = SysKernGetDescription(STRING_COMMAND, 0);
        break;
    }
    BattleBannerDraw(ot, WIDGET_HELP, 0, 0, 0);
}

static void BattleMenuDrawWidgetContents(OT_TYPE* ot, s16 id) {
    switch (id) {
    case WIDGET_STATUS:
        BattleMenuDrawStatus(ot);
        break;
    case WIDGET_COMMAND:
        BattleMenuDrawCommands(ot, g_BattleMenuTables[g_BattleMenuPartySlot]);
        break;
    case WIDGET_ITEM:
        BattleMenuDrawItems(ot);
        break;
    case WIDGET_MAGIC:
        BattleMenuDrawMagic(ot);
        break;
    case WIDGET_ENEMY_SKILL:
        BattleMenuDrawEnemySkills(ot);
        break;
    case WIDGET_SUMMON:
        BattleMenuDrawSummons(ot);
        break;
    case WIDGET_CHANGE: // the texts of Change and Guard have each other's command ids
        BattleSetTextLength(8);
        BattleDrawString(ot, 8, 7, SysKernGetString(STRING_COMMAND, CMD_DEFEND), TEXT_WHITE);
        break;
    case WIDGET_DEFEND:
        BattleSetTextLength(8);
        BattleDrawString(ot, 9, 7, SysKernGetString(STRING_COMMAND, CMD_CHANGE), TEXT_WHITE);
        break;
    case WIDGET_LIMIT:
        BattleMenuDrawLimits(ot);
        break;
    case WIDGET_TARGET_COUNT:
        BattleMenuDrawTargetCount(ot);
        break;
    case WIDGET_TARGET_STATUS:
        BattleMenuDrawTargetStatus(ot);
        break;
    case WIDGET_MANIPULATE:
        BattleMenuDrawManipulate(ot);
        break;
    }
}

// Clips to the part of the widget that is open. Under a list only the title line of the status window is
// left, unless Square is held to look at it.
static void BattleMenuSetWidgetClip(OT_TYPE* ot, s16 id) {
    s32 offsetY;
    s32 y;

    SetDefDrawEnv(&g_BattleWidgetDrawEnv, g_BattleMenuFrames[id].x, g_BattleMenuFrames[id].y + BATTLE_MENU_Y(g_DbIndex),
                  g_BattleMenuFrames[id].w, g_BattleMenuFrames[id].h);
    g_BattleWidgetDrawEnv.isbg = 0;
    g_BattleWidgetDrawEnv.dfe = 1;
    g_BattleWidgetDrawEnv.clip.x = g_BattleMenuFrames[id].offsetX + g_BattleMenuFrames[id].x;
    offsetY = g_BattleMenuFrames[id].offsetY;
    y = g_BattleMenuFrames[id].y;
    g_BattleWidgetDrawEnv.clip.y = g_DbIndex == 0 ? y + offsetY + BATTLE_MENU_Y(0) : offsetY + y + BATTLE_MENU_Y(1);
    g_BattleWidgetDrawEnv.clip.w = g_BattleMenuFrames[id].curW;
    if (id != WIDGET_STATUS || (g_Pad0Keys & PAD_SQUARE)) {
        g_BattleWidgetDrawEnv.clip.h = g_BattleMenuFrames[id].curH;
    } else if (g_BattleWidgetState[WIDGET_ITEM] == WIDGET_STATE_OPEN ||
               g_BattleWidgetState[WIDGET_MAGIC] == WIDGET_STATE_OPEN ||
               g_BattleWidgetState[WIDGET_SUMMON] == WIDGET_STATE_OPEN ||
               g_BattleWidgetState[WIDGET_ENEMY_SKILL] == WIDGET_STATE_OPEN) {
        g_BattleWidgetDrawEnv.clip.h = 10;
    } else {
        g_BattleWidgetDrawEnv.clip.h = g_BattleMenuFrames[WIDGET_STATUS].curH;
    }
    g_BattleWidgetDrawEnv.tpage = MENU_TPAGE(2);
    SetDrawEnv(g_BattlePolyPtr.dr_env, &g_BattleWidgetDrawEnv);
    AddPrim(ot, g_BattlePolyPtr.dr_env);
    g_BattlePolyPtr.dr_env++;
}

// A window of the frame is a picture that fades towards the bottom right. One that is wider than the
// picture is made of two parts, with the shades of the seam worked out.
#define BOX g_BattleMenuFrames[id].boxes[i]

static void BattleMenuDrawFrameWindows(OT_TYPE* ot, s16 id) {
    RECT texWindow;
    s16 i;
    s16 w;
    s16 h;
    s32 topShade;
    s32 bottomShade;

    setRECT(&texWindow, 0, 0, 256, 256);
    BattleSetDrawMode(ot, 0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &texWindow);
    for (i = 0; i < g_BattleMenuFrames[id].boxCount; i++) {
        w = BOX.right - BOX.left + 1;
        h = BOX.bottom - BOX.top + 1;
        if (w < 224) {
            setPolyGT4(g_BattlePolyPtr.polygt4);
            g_BattlePolyPtr.polygt4->x0 = BOX.left;
            g_BattlePolyPtr.polygt4->y0 = BOX.top;
            g_BattlePolyPtr.polygt4->x1 = BOX.right;
            g_BattlePolyPtr.polygt4->y1 = BOX.top;
            g_BattlePolyPtr.polygt4->x2 = BOX.left;
            g_BattlePolyPtr.polygt4->y2 = BOX.bottom;
            g_BattlePolyPtr.polygt4->x3 = BOX.right;
            g_BattlePolyPtr.polygt4->y3 = BOX.bottom;
            g_BattlePolyPtr.polygt4->u0 = 0;
            g_BattlePolyPtr.polygt4->v0 = 0;
            g_BattlePolyPtr.polygt4->u1 = w;
            g_BattlePolyPtr.polygt4->v1 = 0;
            g_BattlePolyPtr.polygt4->u2 = 0;
            g_BattlePolyPtr.polygt4->v2 = h;
            g_BattlePolyPtr.polygt4->u3 = w;
            g_BattlePolyPtr.polygt4->v3 = h;
            g_BattlePolyPtr.polygt4->r0 = 255;
            g_BattlePolyPtr.polygt4->g0 = 255;
            g_BattlePolyPtr.polygt4->b0 = 255;
            g_BattlePolyPtr.polygt4->r1 = 191;
            g_BattlePolyPtr.polygt4->g1 = 191;
            g_BattlePolyPtr.polygt4->b1 = 191;
            g_BattlePolyPtr.polygt4->r2 = 127;
            g_BattlePolyPtr.polygt4->g2 = 127;
            g_BattlePolyPtr.polygt4->b2 = 127;
            g_BattlePolyPtr.polygt4->r3 = 63;
            g_BattlePolyPtr.polygt4->g3 = 63;
            g_BattlePolyPtr.polygt4->b3 = 63;
            g_BattlePolyPtr.polygt4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
            g_BattlePolyPtr.polygt4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
            AddPrim(ot, g_BattlePolyPtr.polygt4);
            g_BattlePolyPtr.polygt4++;
        } else {
            setPolyGT4(g_BattlePolyPtr.polygt4);
            g_BattlePolyPtr.polygt4->x0 = BOX.left;
            g_BattlePolyPtr.polygt4->y0 = BOX.top;
            g_BattlePolyPtr.polygt4->x1 = BOX.left + 224;
            g_BattlePolyPtr.polygt4->y1 = BOX.top;
            g_BattlePolyPtr.polygt4->x2 = BOX.left;
            g_BattlePolyPtr.polygt4->y2 = BOX.bottom;
            g_BattlePolyPtr.polygt4->x3 = BOX.left + 224;
            g_BattlePolyPtr.polygt4->y3 = BOX.bottom;
            g_BattlePolyPtr.polygt4->u0 = 0;
            g_BattlePolyPtr.polygt4->v0 = 0;
            g_BattlePolyPtr.polygt4->u1 = 224;
            g_BattlePolyPtr.polygt4->v1 = 0;
            g_BattlePolyPtr.polygt4->u2 = 0;
            g_BattlePolyPtr.polygt4->v2 = h;
            g_BattlePolyPtr.polygt4->u3 = 224;
            g_BattlePolyPtr.polygt4->v3 = h;
            topShade = 255 - 0x3800 / w;
            g_BattlePolyPtr.polygt4->r0 = 255;
            g_BattlePolyPtr.polygt4->g0 = 255;
            g_BattlePolyPtr.polygt4->b0 = 255;
            g_BattlePolyPtr.polygt4->r1 = topShade;
            g_BattlePolyPtr.polygt4->g1 = topShade;
            g_BattlePolyPtr.polygt4->b1 = topShade;
            g_BattlePolyPtr.polygt4->r2 = 127;
            g_BattlePolyPtr.polygt4->g2 = 127;
            g_BattlePolyPtr.polygt4->b2 = 127;
            bottomShade = 128 - 0x3800 / w;
            g_BattlePolyPtr.polygt4->r3 = bottomShade;
            g_BattlePolyPtr.polygt4->g3 = bottomShade;
            g_BattlePolyPtr.polygt4->b3 = bottomShade;
            g_BattlePolyPtr.polygt4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
            g_BattlePolyPtr.polygt4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
            AddPrim(ot, g_BattlePolyPtr.polygt4);
            g_BattlePolyPtr.polygt4++;
            setPolyGT4(g_BattlePolyPtr.polygt4);
            g_BattlePolyPtr.polygt4->x0 = BOX.left + 224;
            g_BattlePolyPtr.polygt4->y0 = BOX.top;
            g_BattlePolyPtr.polygt4->x1 = BOX.right;
            g_BattlePolyPtr.polygt4->y1 = BOX.top;
            g_BattlePolyPtr.polygt4->x2 = BOX.left + 224;
            g_BattlePolyPtr.polygt4->y2 = BOX.bottom;
            g_BattlePolyPtr.polygt4->x3 = BOX.right;
            g_BattlePolyPtr.polygt4->y3 = BOX.bottom;
            g_BattlePolyPtr.polygt4->u0 = 0;
            g_BattlePolyPtr.polygt4->v0 = 0;
            g_BattlePolyPtr.polygt4->u1 = w + 32;
            g_BattlePolyPtr.polygt4->v1 = 0;
            g_BattlePolyPtr.polygt4->u2 = 0;
            g_BattlePolyPtr.polygt4->v2 = h;
            g_BattlePolyPtr.polygt4->u3 = w + 32;
            g_BattlePolyPtr.polygt4->v3 = h;
            g_BattlePolyPtr.polygt4->r0 = topShade;
            g_BattlePolyPtr.polygt4->g0 = topShade;
            g_BattlePolyPtr.polygt4->b0 = topShade;
            g_BattlePolyPtr.polygt4->r1 = 191;
            g_BattlePolyPtr.polygt4->g1 = 191;
            g_BattlePolyPtr.polygt4->b1 = 191;
            g_BattlePolyPtr.polygt4->r2 = bottomShade;
            g_BattlePolyPtr.polygt4->g2 = bottomShade;
            g_BattlePolyPtr.polygt4->b2 = bottomShade;
            g_BattlePolyPtr.polygt4->r3 = 63;
            g_BattlePolyPtr.polygt4->g3 = 63;
            g_BattlePolyPtr.polygt4->b3 = 63;
            g_BattlePolyPtr.polygt4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
            g_BattlePolyPtr.polygt4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
            AddPrim(ot, g_BattlePolyPtr.polygt4);
            g_BattlePolyPtr.polygt4++;
        }
    }
    setRECT(&texWindow, 96, 224, 32, 32);
    BattleSetDrawMode(ot, 0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &texWindow);
}

static void BattleMenuDrawFrameSprites(OT_TYPE* ot, s16 id) {
    s16 count;
    s16 i;

    g_BattleFrameSpriteCursor.b = g_BattleMenuFrames[id].sprites;
    count = *g_BattleFrameSpriteCursor.h++;
    for (i = 0; i < count; i++) {
        switch (*g_BattleFrameSpriteCursor.b++) {
        case FRAME_SPRITE_8:
            setSprt8(g_BattlePolyPtr.sprt8);
            SetShadeTex(g_BattlePolyPtr.sprt8, 1);
            g_BattlePolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, *g_BattleFrameSpriteCursor.b++ + MENU_CLUT_Y);
            g_BattlePolyPtr.sprt8->u0 = *g_BattleFrameSpriteCursor.b++;
            g_BattlePolyPtr.sprt8->v0 = *g_BattleFrameSpriteCursor.b++;
            g_BattlePolyPtr.sprt8->x0 = *g_BattleFrameSpriteCursor.h++;
            g_BattlePolyPtr.sprt8->y0 = *g_BattleFrameSpriteCursor.h++;
            AddPrim(ot, g_BattlePolyPtr.sprt8);
            g_BattlePolyPtr.sprt8++;
            break;
        case FRAME_SPRITE_16:
            setSprt16(g_BattlePolyPtr.sprt8);
            SetShadeTex(g_BattlePolyPtr.sprt8, 1);
            g_BattlePolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, *g_BattleFrameSpriteCursor.b++ + MENU_CLUT_Y);
            g_BattlePolyPtr.sprt8->u0 = *g_BattleFrameSpriteCursor.b++;
            g_BattlePolyPtr.sprt8->v0 = *g_BattleFrameSpriteCursor.b++;
            g_BattlePolyPtr.sprt8->x0 = *g_BattleFrameSpriteCursor.h++;
            g_BattlePolyPtr.sprt8->y0 = *g_BattleFrameSpriteCursor.h++;
            AddPrim(ot, g_BattlePolyPtr.sprt8);
            g_BattlePolyPtr.sprt8++;
            break;
        case FRAME_SPRITE_ANY:
            setSprt(g_BattlePolyPtr.sprt);
            SetShadeTex(g_BattlePolyPtr.sprt, 1);
            g_BattlePolyPtr.sprt->clut = GetClut(MENU_CLUT_X, *g_BattleFrameSpriteCursor.b++ + MENU_CLUT_Y);
            g_BattlePolyPtr.sprt->u0 = *g_BattleFrameSpriteCursor.b++;
            g_BattlePolyPtr.sprt->v0 = *g_BattleFrameSpriteCursor.b++;
            g_BattlePolyPtr.sprt->x0 = *g_BattleFrameSpriteCursor.h++;
            g_BattlePolyPtr.sprt->y0 = *g_BattleFrameSpriteCursor.h++;
            g_BattlePolyPtr.sprt->w = *g_BattleFrameSpriteCursor.h++;
            g_BattlePolyPtr.sprt->h = *g_BattleFrameSpriteCursor.h++;
            AddPrim(ot, g_BattlePolyPtr.sprt);
            g_BattlePolyPtr.sprt++;
            break;
        }
    }
}

static void BattleMenuQueueWidget(OT_TYPE* ot, s16 id) {
    BattleMenuSetWidgetClip(&ot[g_BattleWidgetLayer * 5], id);
    BattleMenuDrawFrameWindows(&ot[g_BattleWidgetLayer * 5 + 2], id);
    BattleMenuDrawFrameSprites(&ot[g_BattleWidgetLayer * 5 + 3], id);
    BattleMenuDrawWidgetContents(&ot[g_BattleWidgetLayer * 5 + 4], id);
    g_BattleWidgetLayer++;
}

void BattleMenuDrawActiveWidgets(OT_TYPE* ot) {
    s16 i;

    g_BattleWidgetLayer = 0;
    for (i = 0; i < NUM_WIDGETS; i++) {
        if (i == WIDGET_STATUS || (g_BattleWidgetState[i] != WIDGET_STATE_CLOSED && !(g_Pad0Keys & PAD_SQUARE))) {
            if (g_BattleWidgetState[i] != WIDGET_STATE_CLOSED) {
                g_MenuTexturePageX = MENU_TPAGE_X;
                g_MenuTexturePageY = MENU_TPAGE_Y;
                BattleMenuQueueWidget(ot, i);
            }
        }
    }
    BattleMenuDrawFadeAndCursor(ot);
}

// Puts the cursor on the side the action is meant for: on the first enemy, or on the member whose turn it is. If
// that unit can't be picked, the next one that can is taken.
static void BattleMenuInitTarget(void) {
    if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
        if (g_BattleMenuTargetFlags & TARGET_START_ENEMY_ROW) {
            g_BattleTargetMode = TARGET_MODE_ENEMY;
            g_BattleTargetUnit = NUM_PARTY;
        } else {
            g_BattleTargetMode = TARGET_MODE_PARTY;
            g_BattleTargetUnit = 0;
        }
        g_BattleTargetMode |= TARGET_MODE_ALL;
    } else if (g_BattleMenuTargetFlags & TARGET_START_ENEMY_ROW) {
        if (g_BattleMenuTargetFlags & TARGET_ONE_ROW_ONLY) {
            g_BattleTargetMode = TARGET_MODE_ENEMY;
        } else {
            g_BattleTargetMode = TARGET_MODE_ANY;
        }
        g_BattleTargetUnit = NUM_PARTY;
    } else {
        if (g_BattleMenuTargetFlags & TARGET_ONE_ROW_ONLY) {
            g_BattleTargetMode = TARGET_MODE_PARTY;
        } else {
            g_BattleTargetMode = TARGET_MODE_ANY;
        }
        g_BattleTargetUnit = g_BattleMenuPartySlot;
    }
    while (1) {
        if (g_BattleTargetMask == 0 || TARGET_IN_MASK(g_BattleTargetUnit)) {
            break;
        }
        g_BattleTargetUnit = (g_BattleTargetUnit + 1) % NUM_BATTLE_UNIT;
    }
    g_BattleTargetBlinkUnit = g_BattleTargetUnit;
    g_BattleTargetCursorUnit = g_BattleTargetUnit;
}

void BattleMenuManipulateInit(void) {
    MenuTable* table = &g_BattleMenuTables[0][BATTLE_TABLE_MANIPULATE];

    table->column = 0;
    table->row = 0;
    table->colOffset = 0;
    table->rowOffset = 0;
    table->numColumns = 2;
    table->numTotalColumns = 2;
    table->numRowsPerPage = 3;
    table->numTotalRows = 128;
    table->wrapModeX = WRAP_NEXT;
    table->wrapModeY = WRAP_NONE;
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
    g_BattleMenuOpenSoundPlayed = 0;
}

void BattleMenuManipulateUpdate(void) {
    BattleManipulateAttack* attacks;
    MenuTable* table;
    s32 i;

    if (!g_BattleMenuOpenSoundPlayed) {
        BattlePlayMenuSound(MENU_SOUND_OPEN);
        g_BattleMenuOpenSoundPlayed = 1;
    }
    attacks = g_BattleManipulateAttacks;
    table = &g_BattleMenuTables[0][BATTLE_TABLE_MANIPULATE];
    if (g_BattleMenuModalWidgetId == WIDGET_MANIPULATE && !g_BattleMenuInputLocked) {
        if (g_Pad0KeysPressed & PAD_TRIANGLE) {
            BattleTurnOrderPass();
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_NONE;
            for (i = 1; i < NUM_WIDGETS; i++) {
                if (g_BattleWidgetState[i] != WIDGET_STATE_CLOSED) {
                    BattleMenuWidgetClose(i);
                }
            }
            return;
        }
        SysMenuHandleButtons(table);
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            g_BattleMenuInputLocked = 1;
            if (!(attacks[table->rowOffset * 2 + (table->row * 2 + table->column)].menuOptionFlags &
                  MENU_OPTION_DISABLED)) {
                BattlePlayMenuSound(MENU_SOUND_CURSOR);
                g_BattleMenuCommandId = CMD_ENEMY_ATTACK;
                g_BattleMenuActionId = attacks[table->rowOffset * 2 + (table->row * 2 + table->column)].attackIndex;
                g_BattleTargetMask = g_BattleData.targetableMask;
                if (attacks[table->rowOffset * 2 + (table->row * 2 + table->column)].initialCursorAction ==
                    CURSOR_ACTION_TARGET) {
                    g_BattleTargetReturnWidget = WIDGET_MANIPULATE;
                    g_BattleMenuModalWidgetId = WIDGET_STATUS;
                    g_BattleTargetCountActive = 0;
                    // BUG: the place is worked out as in the command window, not as in this list
                    g_BattleMenuTargetFlags =
                        attacks[table->rowOffset * 2 + (table->column * 4 + table->row)].targetFlags;
                    if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
                        g_BattleTargetCountActive = 1;
                    } else {
                        g_BattleTargetCountActive = 0;
                    }
                    BattleMenuInitTarget();
                }
            } else {
                BattlePlayMenuSound(MENU_SOUND_BAD);
            }
        }
    }
}

void BattleMenuManipulateClose(void) {}

void BattleMenuNullInit(void) {}

void BattleMenuNullClose(void) {}

void BattleMenuNullUpdate(void) {}

void BattleMenuTargetStatusInit(void) {}

void BattleMenuTargetStatusUpdate(void) {}

void BattleMenuTargetStatusClose(void) {}

void BattleMenuStatusInit(void) {}

// The status window is always open, so this also runs the menu: it opens the command window of the unit
// whose turn it is and closes everything when the turn is over.
void BattleMenuStatusUpdate(void) {
    s16 changed;
    s16 i;
    u8 unit;
    s32 first;
    s16 slot;
    s32 active;

    BattleUpdateAtbGauges();
    if (g_BattleData.limitReadyMask != g_BattlePrevLimitReadyMask) {
        changed = g_BattleData.limitReadyMask ^ g_BattlePrevLimitReadyMask;
        changed &= g_BattleData.limitReadyMask;
        if (changed) {
            BattlePlayMenuSound(MENU_SOUND_OPEN);
        }
        for (i = 0; i < NUM_PARTY; i++) {
            if ((changed >> i) & 1) {
                BattleBannerSetLimitReady(Savemap.partyID[i]);
            }
        }
    }
    g_BattlePrevLimitReadyMask = g_BattleData.limitReadyMask;
    if (g_Pad0KeysPressed & PAD_SELECT) {
        g_BattleHelpEnabled ^= 1;
    }
    BattleMenuUpdateHpMpBars();
    unit = BattleTurnOrderGetFirst();
    first = unit;
    slot = first;
    active = (u8)first;
    if (active != 0xFF && g_BattleWidgetState[WIDGET_COMMAND] == WIDGET_STATE_CLOSED &&
        g_BattleWidgetState[WIDGET_MANIPULATE] == WIDGET_STATE_CLOSED) {
        if (active >= NUM_PARTY) {
            g_BattleManipulatedEnemy = active - NUM_PARTY;
            g_BattleMenuModalWidgetId = WIDGET_MANIPULATE;
            BattleMenuWidgetOpen(-1, -1, WIDGET_MANIPULATE);
        } else {
            g_BattleMenuPartySlot = slot;
            g_BattleMenuModalWidgetId = WIDGET_COMMAND;
            BattleMenuWidgetOpen(-1, -1, WIDGET_COMMAND);
        }
    }
    if (g_BattleWidgetState[WIDGET_COMMAND] != WIDGET_STATE_CLOSED && (unit == 0xFF || unit != g_BattleMenuPartySlot)) {
        for (i = 1; i < NUM_WIDGETS; i++) {
            if (g_BattleWidgetState[i] != WIDGET_STATE_CLOSED) {
                BattleMenuWidgetClose(i);
            }
        }
        g_BattleMenuModalWidgetId = WIDGET_NONE;
    }
    if (g_BattleWidgetState[WIDGET_MANIPULATE] != WIDGET_STATE_CLOSED &&
        (unit == 0xFF || unit != g_BattleManipulatedEnemy + NUM_PARTY)) {
        for (i = 1; i < NUM_WIDGETS; i++) {
            if (g_BattleWidgetState[i] != WIDGET_STATE_CLOSED) {
                BattleMenuWidgetClose(i);
            }
        }
        g_BattleMenuModalWidgetId = WIDGET_NONE;
    }
}

void BattleMenuStatusClose(void) {}

void BattleMenuTargetCountInit(void) {
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_TARGET_COUNT];

    g_BattleMenuFrames[WIDGET_TARGET_COUNT].sprites = g_BattleTargetCountKind == TARGET_COUNT_ALL_QUAD
                                                          ? g_BattleTargetCountSprites[1]
                                                          : g_BattleTargetCountSprites[0];
    g_BattleMenuFrames[WIDGET_TARGET_COUNT].h = g_BattleTargetCountKind == TARGET_COUNT_ALL_QUAD
                                                    ? g_BattleTargetCountHeights[1]
                                                    : g_BattleTargetCountHeights[0];
    g_BattleMenuFrames[WIDGET_TARGET_COUNT].boxes[0].bottom =
        (g_BattleTargetCountKind == TARGET_COUNT_ALL_QUAD ? g_BattleTargetCountHeights[1]
                                                          : g_BattleTargetCountHeights[0]) -
        3;
    if (!g_BattleCursorMemory) {
        table->column = 0;
        table->row = 0;
        table->colOffset = 0;
        table->rowOffset = 0;
    }
    table->numColumns = 1;
    table->numTotalColumns = 1;
    if (g_BattleTargetCountKind == TARGET_COUNT_ALL_QUAD) {
        table->numRowsPerPage = 4;
        table->numTotalRows = 4;
    } else {
        table->numRowsPerPage = 2;
        table->numTotalRows = 2;
    }
    table->wrapModeX = WRAP_NONE;
    table->wrapModeY = WRAP_SAME;
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
}

void BattleMenuTargetCountUpdate(void) {
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_TARGET_COUNT];
    s32 row;

    if (g_BattleMenuModalWidgetId == WIDGET_TARGET_COUNT && !g_BattleMenuInputLocked) {
        SysMenuHandleButtons(table);
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            g_BattleMenuInputLocked = 1;
            row = table->row;
            if (row != 0) {
                switch (g_BattleTargetCountKind) {
                case TARGET_COUNT_ALL:
                    if (row == g_BattleTargetCountKind) {
                        if (g_BattleAllUsesLeft == 0) {
                            BattlePlayMenuSound(MENU_SOUND_BAD);
                            return;
                        }
                        g_BattleTargetCountActive = 1;
                        g_BattleMenuTargetFlags |= TARGET_MULTIPLE_DEFAULT;
                    } else {
                        g_BattleTargetCountActive = 0;
                        g_BattleMenuTargetFlags &= ~TARGET_MULTIPLE_DEFAULT;
                    }
                    break;
                case TARGET_COUNT_QUAD:
                    g_BattleTargetCountActive = 0;
                    g_BattleMenuTargetFlags &= ~TARGET_MULTIPLE_DEFAULT;
                    break;
                case TARGET_COUNT_ALL_QUAD:
                    // BUG: row 1 is "all" too, but only row 3 is taken for it
                    if (row == g_BattleTargetCountKind) {
                        g_BattleTargetCountActive = 1;
                        g_BattleMenuTargetFlags |= TARGET_MULTIPLE_DEFAULT;
                    } else {
                        g_BattleTargetCountActive = 0;
                        g_BattleMenuTargetFlags &= ~TARGET_MULTIPLE_DEFAULT;
                    }
                    break;
                }
            } else {
                g_BattleTargetCountActive = 0;
                g_BattleMenuTargetFlags &= ~TARGET_MULTIPLE_DEFAULT;
            }
            BattleMenuInitTarget();
            g_BattleMenuModalWidgetId = WIDGET_STATUS;
            g_BattleTargetReturnWidget = WIDGET_TARGET_COUNT;
            BattlePlayMenuSound(MENU_SOUND_CURSOR);
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = g_BattleTargetCountReturnWidget;
            BattleMenuWidgetClose(WIDGET_TARGET_COUNT);
            BattlePlayMenuSound(MENU_SOUND_BACK);
        }
    }
}

void BattleMenuTargetCountClose(void) {}

void BattleMenuCommandInit(void) {
    MenuTable* table;
    s16 columns;

    g_BattleMenuOpenSoundPlayed = 0;
    columns = g_ActiveCharacters[g_BattleMenuPartySlot].numCommandColumns;
    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_COMMAND];
    g_BattleMenuFrames[WIDGET_COMMAND].sprites = g_BattleCommandWindowSprites[columns - 1];
    g_BattleMenuFrames[WIDGET_COMMAND].w = g_BattleCommandWindowWidths[columns - 1];
    g_BattleMenuFrames[WIDGET_COMMAND].boxes[0].right = g_BattleCommandWindowWidths[columns - 1] - 3;
    if (!g_BattleCursorMemory) {
        table->column = 0;
        table->row = 0;
        table->colOffset = 0;
        table->rowOffset = 0;
    }
    table->numRowsPerPage = 4;
    table->numTotalRows = 4;
    table->numColumns = columns;
    table->numTotalColumns = columns;
    table->wrapModeX = WRAP_NONE;
    table->wrapModeY = WRAP_SAME;
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
}

// Left of the first column is Change, right of the last one is Defend.
void BattleMenuCommandUpdate(void) {
    MenuTable* table;
    ActiveCharCommandMenu* commands;
    s16 oldColumn;
    s16 oldRow;
    s32 columnStep;
    s32 rowStep;
    s32 i;
    s32 column;

    if (!g_BattleMenuOpenSoundPlayed) {
        BattlePlayMenuSound(MENU_SOUND_OPEN);
        g_BattleMenuOpenSoundPlayed = 1;
    }
    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_COMMAND];
    commands = g_ActiveCharacters[g_BattleMenuPartySlot].commandMenu;
    if (g_BattleMenuModalWidgetId == WIDGET_COMMAND && !g_BattleMenuInputLocked) {
        if (g_Pad0KeysPressed & PAD_TRIANGLE) {
            BattleTurnOrderPass();
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_NONE;
            for (i = 1; i < NUM_WIDGETS; i++) {
                if (g_BattleWidgetState[i] != WIDGET_STATE_CLOSED) {
                    BattleMenuWidgetClose(i);
                }
            }
            return;
        }
        oldColumn = table->column;
        oldRow = table->row;
        SysMenuHandleButtons(table);
        rowStep = table->row - oldRow;
        columnStep = table->column - oldColumn;
        // step over the commands that can't be used
        while (1) {
            if (commands[table->column * 4 + table->row].menuOptionFlags == 0) {
                break;
            }
            table->row += rowStep;
            table->column += columnStep;
        }
        if (table->column == oldColumn && ((g_Pad0KeysPressed & PAD_LEFT) || (g_Pad0KeysRepeat & PAD_LEFT))) {
            BattlePlayMenuSound(MENU_SOUND_CURSOR);
            g_BattleMenuCommandId = CMD_CHANGE;
            g_BattleMenuModalWidgetId = WIDGET_CHANGE;
            BattleMenuWidgetOpen(g_BattleMenuFrames[WIDGET_COMMAND].x - 48, (table->row * 12) | 3, WIDGET_CHANGE);
            g_BattleMenuInputLocked = 1;
            return;
        }
        column = table->column;
        if (column == oldColumn && ((g_Pad0KeysPressed & PAD_RIGHT) || (g_Pad0KeysRepeat & PAD_RIGHT))) {
            BattlePlayMenuSound(MENU_SOUND_CURSOR);
            g_BattleMenuCommandId = CMD_DEFEND;
            g_BattleMenuModalWidgetId = WIDGET_DEFEND;
            BattleMenuWidgetOpen(g_BattleMenuFrames[WIDGET_COMMAND].x + g_BattleMenuFrames[WIDGET_COMMAND].w - 8,
                                 (table->row * 12) | 3, WIDGET_DEFEND);
            g_BattleMenuInputLocked = 1;
            return;
        }
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            g_BattleMenuInputLocked = 1;
            if (commands[table->column * 4 + table->row].menuOptionFlags == 0) {
                BattlePlayMenuSound(MENU_SOUND_CURSOR);
                g_BattleMenuCommandId = commands[table->column * 4 + table->row].id;
                g_BattleTargetMask = g_BattleData.targetableMask;
                switch (commands[table->column * 4 + table->row].initialCursorAction) {
                case CURSOR_ACTION_TARGET:
                    g_BattleTargetReturnWidget = WIDGET_COMMAND;
                    g_BattleMenuModalWidgetId = WIDGET_STATUS;
                    g_BattleTargetCountActive = 0;
                    g_BattleMenuTargetFlags = commands[table->column * 4 + table->row].targetFlags;
                    if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
                        g_BattleTargetCountActive = 1;
                    } else {
                        g_BattleTargetCountActive = 0;
                    }
                    BattleMenuInitTarget();
                    break;
                case CURSOR_ACTION_MAGIC:
                    g_BattleMenuModalWidgetId = WIDGET_MAGIC;
                    BattleMenuWidgetOpen(-1, -1, WIDGET_MAGIC);
                    break;
                case CURSOR_ACTION_SUMMON:
                    g_BattleMenuModalWidgetId = WIDGET_SUMMON;
                    g_BattleMenuInputLocked = 1;
                    BattleMenuWidgetOpen(-1, -1, WIDGET_SUMMON);
                    break;
                case CURSOR_ACTION_ENEMY_SKILL:
                    g_BattleMenuModalWidgetId = WIDGET_ENEMY_SKILL;
                    g_BattleMenuInputLocked = 1;
                    BattleMenuWidgetOpen(-1, -1, WIDGET_ENEMY_SKILL);
                    break;
                case CURSOR_ACTION_ITEM:
                case CURSOR_ACTION_THROW:
                    g_BattleMenuModalWidgetId = WIDGET_ITEM;
                    BattleMenuWidgetOpen(-1, -1, WIDGET_ITEM);
                    break;
                case CURSOR_ACTION_LIMIT:
                    g_BattleMenuModalWidgetId = WIDGET_LIMIT;
                    g_BattleMenuInputLocked = 1;
                    g_BattleMenuLimitSlot = g_BattleMenuPartySlot;
                    BattleMenuWidgetOpen(-1, -1, WIDGET_LIMIT);
                    break;
                }
            } else {
                BattlePlayMenuSound(MENU_SOUND_BAD);
            }
        }
    }
}

void BattleMenuCommandClose(void) {}

void BattleMenuItemInit(void) {
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM];

    if (!g_BattleCursorMemory) {
        table->column = 0;
        table->row = 0;
        table->colOffset = 0;
        table->rowOffset = 0;
    }
    table->numColumns = 2;
    table->numRowsPerPage = 3;
    table->numTotalColumns = 2;
    table->numTotalRows = 3;
    table->wrapModeX = WRAP_NEXT;
    table->wrapModeY = WRAP_NONE;
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
}

void BattleMenuItemUpdate(void) {
    BattleItemEntry* items = g_BattleItemList;
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM];
    BattleItemEntry* item;
    s16 index;

    if (g_BattleMenuModalWidgetId == WIDGET_ITEM && !g_BattleMenuInputLocked) {
        SysMenuHandleButtons(table);
        if (table->scrolling == SCROLL_NONE) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                g_BattleMenuInputLocked = 1;
                index = table->column + table->row * 2 + table->rowOffset * 2;
                item = &items[index];
                if (item->id != ITEM_NONE) {
                    BattlePlayMenuSound(MENU_SOUND_CURSOR);
                    g_BattleMenuActionId = item->id;
                    g_BattleMenuTargetFlags = item->targetFlags;
                    if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
                        g_BattleTargetCountActive = 1;
                    } else {
                        g_BattleTargetCountActive = 0;
                    }
                    g_BattleMenuListIndex = index;
                    BattleMenuInitTarget();
                    g_BattleMenuModalWidgetId = WIDGET_STATUS;
                    g_BattleTargetReturnWidget = WIDGET_ITEM;
                    g_BattleTargetStatusKind = SysKernGetConditionSubmenu(STRING_ITEM, items[index].id);
                    if (g_BattleTargetStatusKind != -1) {
                        BattleMenuWidgetOpen(-1, -1, WIDGET_TARGET_STATUS);
                    }
                } else {
                    BattlePlayMenuSound(MENU_SOUND_BAD);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                BattlePlayMenuSound(MENU_SOUND_BACK);
                g_BattleMenuInputLocked = 1;
                g_BattleMenuModalWidgetId = WIDGET_COMMAND;
                BattleMenuWidgetClose(WIDGET_ITEM);
            }
        }
    }
}

void BattleMenuItemClose(void) {}

void BattleMenuMagicInit(void) {
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC];

    if (!g_BattleCursorMemory) {
        table->column = 0;
        table->row = 0;
        table->colOffset = 0;
        table->rowOffset = 0;
    }
    table->numColumns = 3;
    table->numRowsPerPage = 3;
    table->numTotalColumns = 3;
    table->numTotalRows = NUM_MAGICS / 3;
    table->wrapModeX = WRAP_NEXT;
    table->wrapModeY = WRAP_NONE;
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
}

void BattleMenuMagicUpdate(void) {
    ActiveCharacterData* units = g_ActiveCharacters;
    MagicRecord* spells = g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic;
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_MAGIC];
    s32 index;

    if (g_BattleMenuModalWidgetId == WIDGET_MAGIC && !g_BattleMenuInputLocked) {
        SysMenuHandleButtons(table);
        if (table->scrolling == SCROLL_NONE) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                g_BattleMenuInputLocked = 1;
                index = table->column + table->row * 3 + table->rowOffset * 3;
                if (units[g_BattleMenuPartySlot].mp >= spells[index].mpCost && spells[index].id != SPELL_NONE) {
                    BattlePlayMenuSound(MENU_SOUND_CURSOR);
                    g_BattleMenuActionId = spells[index].id;
                    g_BattleMenuTargetFlags = spells[index].targetFlags;
                    if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
                        g_BattleTargetCountActive = 1;
                    } else {
                        g_BattleTargetCountActive = 0;
                    }
                    g_BattleMenuListIndex = index;
                    if (spells[index].menuOptionFlags & MENU_OPTION_MULTI_TARGET) {
                        g_BattleMenuModalWidgetId = WIDGET_TARGET_COUNT;
                        g_BattleTargetCountReturnWidget = WIDGET_MAGIC;
                        BattleMenuWidgetOpen(-1, -1, WIDGET_TARGET_COUNT);
                        g_BattleAllUsesLeft = spells[index].allAttacksLeft;
                        g_BattleQuadUsesLeft = spells[index].quadraAttacksLeft;
                        // MENU_OPTION_ALL_TARGETS and the bit after it
                        g_BattleTargetCountKind = (spells[index].menuOptionFlags >> 2) & 3;
                    } else {
                        BattleMenuInitTarget();
                        g_BattleMenuModalWidgetId = WIDGET_STATUS;
                        g_BattleTargetReturnWidget = WIDGET_MAGIC;
                        g_BattleTargetStatusKind = SysKernGetConditionSubmenu(STRING_MAGIC, spells[index].id);
                        if (g_BattleTargetStatusKind != -1) {
                            BattleMenuWidgetOpen(-1, -1, WIDGET_TARGET_STATUS);
                        }
                    }
                } else {
                    BattlePlayMenuSound(MENU_SOUND_BAD);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                BattlePlayMenuSound(MENU_SOUND_BACK);
                g_BattleMenuInputLocked = 1;
                g_BattleMenuModalWidgetId = WIDGET_COMMAND;
                BattleMenuWidgetClose(WIDGET_MAGIC);
            }
        }
    }
}

void BattleMenuMagicClose(void) {}

void BattleMenuChangeInit(void) {}

void BattleMenuChangeUpdate(void) {
    if (g_BattleMenuModalWidgetId == WIDGET_CHANGE && !g_BattleMenuInputLocked) {
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            BattlePlayMenuSound(MENU_SOUND_CURSOR);
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_NONE;
            BattleQueuePendingAction(g_BattleMenuPartySlot, g_BattleMenuCommandId, g_BattleMenuActionId,
                                     g_BattleTargetMask, g_BattleTargetCountActive, g_BattleMenuListIndex);
            BattleMenuWidgetClose(WIDGET_COMMAND);
            BattleMenuWidgetClose(WIDGET_CHANGE);
        } else if ((g_Pad0KeysPressed & PAD_CROSS) || (g_Pad0KeysPressed & PAD_RIGHT)) {
            BattlePlayMenuSound(MENU_SOUND_BACK);
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_COMMAND;
            BattleMenuWidgetClose(WIDGET_CHANGE);
        }
    }
}

void BattleMenuChangeClose(void) {}

void BattleMenuDefendInit(void) {}

void BattleMenuDefendUpdate(void) {
    if (g_BattleMenuModalWidgetId == WIDGET_DEFEND && !g_BattleMenuInputLocked) {
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            BattlePlayMenuSound(MENU_SOUND_CURSOR);
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_NONE;
            BattleQueuePendingAction(g_BattleMenuPartySlot, g_BattleMenuCommandId, g_BattleMenuActionId,
                                     g_BattleTargetMask, g_BattleTargetCountActive, g_BattleMenuListIndex);
            BattleMenuWidgetClose(WIDGET_DEFEND);
            BattleMenuWidgetClose(WIDGET_COMMAND);
        } else if ((g_Pad0KeysPressed & PAD_CROSS) || (g_Pad0KeysPressed & PAD_LEFT)) {
            BattlePlayMenuSound(MENU_SOUND_BACK);
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_COMMAND;
            BattleMenuWidgetClose(WIDGET_DEFEND);
        }
    }
}

void BattleMenuDefendClose(void) {}

void BattleMenuSummonInit(void) {
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON];

    if (!g_BattleCursorMemory) {
        table->column = 0;
        table->row = 0;
        table->colOffset = 0;
        table->rowOffset = 0;
    }
    table->numColumns = 2;
    table->numRowsPerPage = 3;
    table->numTotalColumns = 2;
    table->numTotalRows = NUM_SUMMONS / 2;
    table->wrapModeX = WRAP_NEXT;
    table->wrapModeY = WRAP_NONE;
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
}

void BattleMenuSummonUpdate(void) {
    ActiveCharacterData* units = g_ActiveCharacters;
    MagicRecord* summons = &g_ActiveCharacters[g_BattleMenuPartySlot].enabledMagic[SUMMON_START];
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_SUMMON];
    s32 index;

    if (g_BattleMenuModalWidgetId == WIDGET_SUMMON && !g_BattleMenuInputLocked) {
        SysMenuHandleButtons(table);
        if (table->scrolling == SCROLL_NONE) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                g_BattleMenuInputLocked = 1;
                index = table->column + table->row * 2 + table->rowOffset * 2;
                if (units[g_BattleMenuPartySlot].mp >= summons[index].mpCost && summons[index].id != SPELL_NONE &&
                    summons[index].usesLeft != 0) {
                    BattlePlayMenuSound(MENU_SOUND_CURSOR);
                    g_BattleMenuActionId = summons[index].id;
                    g_BattleMenuListIndex = index;
                    g_BattleMenuTargetFlags = summons[index].targetFlags;
                    if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
                        g_BattleTargetCountActive = 1;
                    } else {
                        g_BattleTargetCountActive = 0;
                    }
                    BattleMenuInitTarget();
                    g_BattleMenuModalWidgetId = WIDGET_STATUS;
                    g_BattleTargetReturnWidget = WIDGET_SUMMON;
                } else {
                    BattlePlayMenuSound(MENU_SOUND_BAD);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                BattlePlayMenuSound(MENU_SOUND_BACK);
                g_BattleMenuInputLocked = 1;
                g_BattleMenuModalWidgetId = WIDGET_COMMAND;
                BattleMenuWidgetClose(WIDGET_SUMMON);
            }
        }
    }
}

void BattleMenuSummonClose(void) {}

void BattleMenuEnemySkillInit(void) {
    if (!g_BattleCursorMemory) {
        g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].column = 0;
        g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].row = 0;
        g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].colOffset = 0;
        g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].rowOffset = 0;
    }
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].numColumns = 2;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].numRowsPerPage = 3;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].numTotalColumns = 2;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].numTotalRows = 20;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].wrapModeX = WRAP_NONE;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].wrapModeY = WRAP_NONE;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].scrollAnimX = 0;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].scrollAnimY = 0;
    g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].scrolling = SCROLL_NONE;
}

void BattleMenuEnemySkillUpdate(void) {
    if (g_BattleMenuModalWidgetId == WIDGET_ENEMY_SKILL && !g_BattleMenuInputLocked) {
        SysMenuHandleButtons(&g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL]);
        if (g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ENEMY_SKILL].scrolling == SCROLL_NONE) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                g_BattleMenuInputLocked = 1;
                BattleMenuInitTarget();
                g_BattleMenuModalWidgetId = WIDGET_STATUS;
                g_BattleTargetReturnWidget = WIDGET_ENEMY_SKILL;
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                g_BattleMenuInputLocked = 1;
                g_BattleMenuModalWidgetId = WIDGET_COMMAND;
                BattleMenuWidgetClose(WIDGET_ENEMY_SKILL);
            }
        }
    }
}

void BattleMenuEnemySkillClose(void) {}

void BattleMenuLimitInit(void) {
    MenuTable* table;
    s32 size;
    u8 count;

    count = g_ActiveCharacters[g_BattleMenuPartySlot].limits.activeLimits;
    size = count - 1;
    g_BattleLimitCount = count;
    g_BattleMenuFrames[WIDGET_LIMIT].sprites = g_BattleLimitWindowSprites[size];
    g_BattleMenuFrames[WIDGET_LIMIT].h = g_BattleLimitWindowHeights[size];
    g_BattleMenuFrames[WIDGET_LIMIT].boxes[0].bottom = g_BattleLimitWindowHeights[size] - 3;
    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_LIMIT];
    if (!g_BattleCursorMemory) {
        table->column = 0;
        table->row = 0;
        table->colOffset = 0;
        table->rowOffset = 0;
    }
    table->numColumns = 1;
    table->numRowsPerPage = g_BattleLimitCount;
    table->numTotalColumns = 1;
    table->numTotalRows = g_BattleLimitCount;
    table->wrapModeX = WRAP_NONE;
    if (g_BattleLimitCount == 1) {
        table->wrapModeY = WRAP_NONE;
    } else {
        table->wrapModeY = WRAP_SAME;
    }
    table->scrollAnimX = 0;
    table->scrollAnimY = 0;
    table->scrolling = SCROLL_NONE;
}

void BattleMenuLimitUpdate(void) {
    BattleLimitData* limits = &g_ActiveCharacters[g_BattleMenuLimitSlot].limits;
    MenuTable* table = &g_BattleMenuTables[g_BattleMenuLimitSlot][BATTLE_TABLE_LIMIT];

    if (g_BattleMenuModalWidgetId == WIDGET_LIMIT && !g_BattleMenuInputLocked) {
        SysMenuHandleButtons(table);
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            BattlePlayMenuSound(MENU_SOUND_CURSOR);
            g_BattleMenuTargetFlags = limits->targetFlags[table->row];
            if (g_BattleMenuTargetFlags & TARGET_MULTIPLE_DEFAULT) {
                g_BattleTargetCountActive = 1;
            } else {
                g_BattleTargetCountActive = 0;
            }
            g_BattleMenuActionId = limits->limitId[table->row];
            BattleMenuInitTarget();
            g_BattleTargetReturnWidget = WIDGET_LIMIT;
            g_BattleMenuModalWidgetId = WIDGET_STATUS;
            g_BattleMenuInputLocked = 1;
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            BattlePlayMenuSound(MENU_SOUND_BACK);
            g_BattleMenuInputLocked = 1;
            g_BattleMenuModalWidgetId = WIDGET_COMMAND;
            BattleMenuWidgetClose(WIDGET_LIMIT);
        }
    }
}

void BattleMenuLimitClose(void) {}

// Windows open from their middle: the status window by one line a frame, the others in five or six frames.
static void BattleMenuWidgetGrow(s16 id) {
    if (id == WIDGET_STATUS) {
        g_BattleMenuFrames[id].curH++;
        g_BattleMenuFrames[id].curW += g_BattleMenuFrames[id].w / 45;
    } else {
        g_BattleMenuFrames[id].curW += g_BattleMenuFrames[id].w / 5;
        g_BattleMenuFrames[id].curH += g_BattleMenuFrames[id].h / 5;
    }
    if (g_BattleMenuFrames[id].curW > g_BattleMenuFrames[id].w &&
        g_BattleMenuFrames[id].curH > g_BattleMenuFrames[id].h) {
        g_BattleWidgetState[id] = WIDGET_STATE_OPEN;
    }
    if (g_BattleMenuFrames[id].curW > g_BattleMenuFrames[id].w) {
        g_BattleMenuFrames[id].curW = g_BattleMenuFrames[id].w;
    }
    if (g_BattleMenuFrames[id].curH > g_BattleMenuFrames[id].h) {
        g_BattleMenuFrames[id].curH = g_BattleMenuFrames[id].h;
    }
    g_BattleMenuFrames[id].offsetX = g_BattleMenuFrames[id].w / 2 - g_BattleMenuFrames[id].curW / 2;
    g_BattleMenuFrames[id].offsetY = g_BattleMenuFrames[id].h / 2 - g_BattleMenuFrames[id].curH / 2;
}

static void BattleMenuWidgetShrink(s16 id) {
    g_BattleMenuFrames[id].curW -= g_BattleMenuFrames[id].w / 4;
    g_BattleMenuFrames[id].curH -= g_BattleMenuFrames[id].h / 4;
    if (g_BattleMenuFrames[id].curW <= 0) {
        if (g_BattleMenuFrames[id].curH <= 0) {
            g_BattleWidgetState[id] = WIDGET_STATE_CLOSED;
        }
        if (g_BattleMenuFrames[id].curW <= 0) {
            g_BattleMenuFrames[id].curW = 1;
        }
    }
    if (g_BattleMenuFrames[id].curH <= 0) {
        g_BattleMenuFrames[id].curH = 1;
    }
    g_BattleMenuFrames[id].offsetX = g_BattleMenuFrames[id].w / 2 - g_BattleMenuFrames[id].curW / 2;
    g_BattleMenuFrames[id].offsetY = g_BattleMenuFrames[id].h / 2 - g_BattleMenuFrames[id].curH / 2;
}

static void BattleMenuCloseAllWidgets(void) {
    s16 i;

    for (i = 0; i < NUM_WIDGETS; i++) {
        g_BattleWidgetState[i] = WIDGET_STATE_CLOSED;
    }
}

// The nearest target on that side of the screen from `unit`, or `unit` itself.
// direction: 0 = up, then clockwise in steps of 45 degrees
// With a prototype the callers would convert the arguments, and the original does not.
static s16 BattleMenuFindTargetInDirection(unit, mode, direction)
s16 unit;
s16 mode;
s16 direction;
{
    s16 units[12];
    s16 xs[12];
    s16 ys[12];
    s16 i;
    s16 count;
    s16 x;
    s16 y;
    s16 otherX;
    s16 otherY;
    s16 inDirection;
    s16 minDistance;
    s16 distance;
    s16 nearest;

    count = 0;
    x = g_BattleModelScreenPos[unit].x;
    y = g_BattleModelScreenPos[unit].y;
    // the last one is the slot of the effect model, for which g_BattleModelScreenPos has no place
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if (i == unit) {
            continue;
        }
        if (mode == TARGET_MODE_PARTY && i >= NUM_PARTY) {
            continue;
        }
        if (mode == TARGET_MODE_ENEMY && i < NUM_PARTY) {
            continue;
        }
        if (!TARGET_IN_MASK(i)) {
            continue;
        }
        otherX = g_BattleModelScreenPos[i].x;
        otherY = g_BattleModelScreenPos[i].y;
        switch (direction) {
        case 0:
            inDirection = abs(x - otherX) <= abs(y - otherY) && y >= otherY;
            break;
        case 4:
            inDirection = abs(x - otherX) <= abs(y - otherY) && otherY >= y;
            break;
        case 2:
            inDirection = abs(x - otherX) >= abs(y - otherY) && otherX >= x;
            break;
        case 6:
            inDirection = abs(x - otherX) >= abs(y - otherY) && x >= otherX;
            break;
        case 1:
            inDirection = y >= otherY && otherX >= x;
            break;
        case 7:
            inDirection = y >= otherY && x >= otherX;
            break;
        case 3:
            inDirection = otherY >= y && otherX >= x;
            break;
        case 5:
            inDirection = otherY >= y && x >= otherX;
            break;
        }
        if (inDirection) {
            units[count] = i;
            xs[count] = otherX;
            ys[count] = otherY;
            count++;
        }
    }
    if (count == 0) {
        return unit;
    }
    minDistance = 32000;
    for (i = 0; i < count; i++) {
        distance = (abs(x - xs[i]) + abs(y - ys[i])) >> 1;
        if (distance < minDistance) {
            minDistance = distance;
            nearest = units[i];
        }
    }
    return nearest;
}

// The next target after the one under the cursor. In mode ANY it stays on the same side while there are any.
static void BattleMenuNextTarget(s32 mode) {
    s32 mask;

    switch (mode) {
    case TARGET_MODE_ANY:
        if (g_BattleTargetMask == 0) {
            break;
        }
        if ((g_BattleTargetUnit < NUM_PARTY && (g_BattleTargetMask & PARTY_TEAM_MASK)) ||
            (g_BattleTargetUnit >= NUM_PARTY && !(g_BattleTargetMask & ENEMY_UNIT_MASK))) {
            do {
                g_BattleTargetUnit = (g_BattleTargetUnit + 1) % NUM_PARTY;
            } while (!TARGET_IN_MASK(g_BattleTargetUnit));
        } else {
            do {
                if (++g_BattleTargetUnit >= NUM_BATTLE_UNIT) {
                    g_BattleTargetUnit = NUM_PARTY;
                }
            } while (!TARGET_IN_MASK(g_BattleTargetUnit));
        }
        break;
    case TARGET_MODE_PARTY:
        if (g_BattleTargetMask & PARTY_TEAM_MASK) {
            do {
                g_BattleTargetUnit = (g_BattleTargetUnit + 1) % NUM_PARTY;
            } while (!TARGET_IN_MASK(g_BattleTargetUnit));
        }
        break;
    case TARGET_MODE_ENEMY:
        mask = g_BattleTargetMask;
        if (mask & ENEMY_UNIT_MASK) {
            do {
                if (++g_BattleTargetUnit >= NUM_BATTLE_UNIT) {
                    g_BattleTargetUnit = NUM_PARTY;
                }
            } while (!((mask >> g_BattleTargetUnit) & 1));
        }
        break;
    }
}

// Moves the target cursor with the pad: along the party with Up and Down, elsewhere to the nearest target on
// that side. With a whole side picked, Left and Right switch sides.
static void BattleMenuUpdateTarget(void) {
    u32 keys;
    u16 pressed;
    u16 repeat;
    u32 targets;
    s32 mask;

    pressed = g_Pad0KeysPressed;
    repeat = g_Pad0KeysRepeat;
    keys = (repeat | pressed) >> 12;
    switch (g_BattleTargetMode) {
    case TARGET_MODE_ANY:
    case TARGET_MODE_PARTY:
    case TARGET_MODE_ENEMY:
        if (!TARGET_IN_MASK(g_BattleTargetUnit)) {
            BattleMenuNextTarget(g_BattleTargetMode);
        } else {
            switch (keys) {
            case PAD_UP >> 12:
                if (g_BattleTargetMode == TARGET_MODE_ENEMY || g_BattleTargetUnit >= NUM_PARTY) {
                    g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 0);
                } else {
                    do {
                        g_BattleTargetUnit--;
                        if ((s8)g_BattleTargetUnit < 0) {
                            g_BattleTargetUnit = NUM_PARTY - 1;
                        }
                    } while (!TARGET_IN_MASK(g_BattleTargetUnit));
                }
                break;
            case PAD_DOWN >> 12:
                if (g_BattleTargetMode == TARGET_MODE_ENEMY || g_BattleTargetUnit >= NUM_PARTY) {
                    g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 4);
                } else {
                    do {
                        g_BattleTargetUnit = (g_BattleTargetUnit + 1) % NUM_PARTY;
                    } while (!TARGET_IN_MASK(g_BattleTargetUnit));
                }
                break;
            case PAD_RIGHT >> 12:
                g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 2);
                break;
            case PAD_LEFT >> 12:
                g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 6);
                break;
            case (PAD_UP | PAD_RIGHT) >> 12:
                g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 1);
                break;
            case (PAD_UP | PAD_LEFT) >> 12:
                g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 7);
                break;
            case (PAD_DOWN | PAD_RIGHT) >> 12:
                g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 3);
                break;
            case (PAD_DOWN | PAD_LEFT) >> 12:
                g_BattleTargetUnit = BattleMenuFindTargetInDirection(g_BattleTargetUnit, g_BattleTargetMode, 5);
                break;
            }
        }
        g_BattleTargetCursorUnit = g_BattleTargetUnit;
        break;
    case TARGET_MODE_ALL:
        if (g_BattleTargetMask != 0) {
            do {
                g_BattleTargetBlinkUnit = (g_BattleTargetBlinkUnit + 1) % NUM_BATTLE_UNIT;
            } while (!TARGET_IN_MASK(g_BattleTargetBlinkUnit));
            g_BattleTargetCursorUnit = g_BattleTargetBlinkUnit;
        }
        break;
    case TARGET_MODE_ALL_PARTY:
        if (g_BattleTargetMask & PARTY_TEAM_MASK) {
            do {
                g_BattleTargetBlinkUnit = (g_BattleTargetBlinkUnit + 1) % NUM_PARTY;
            } while (!TARGET_IN_MASK(g_BattleTargetBlinkUnit));
            g_BattleTargetCursorUnit = g_BattleTargetBlinkUnit;
        }
        break;
    case TARGET_MODE_ALL_ENEMIES:
        targets = g_BattleTargetMask;
        if (targets & ENEMY_UNIT_MASK) {
            mask = targets;
            do {
                if (++g_BattleTargetBlinkUnit >= NUM_BATTLE_UNIT) {
                    g_BattleTargetBlinkUnit = NUM_PARTY;
                }
            } while (!((mask >> g_BattleTargetBlinkUnit) & 1));
            g_BattleTargetCursorUnit = g_BattleTargetBlinkUnit;
        }
        break;
    case 8: // no such mode, but without it the switch compiles to other code
        break;
    }
    switch (g_BattleTargetMode) {
    case TARGET_MODE_ALL_PARTY:
    case TARGET_MODE_ALL_ENEMIES:
        if (((g_Pad0KeysPressed & PAD_RIGHT) || (g_Pad0KeysPressed & PAD_LEFT)) &&
            !(g_BattleMenuTargetFlags & TARGET_ONE_ROW_ONLY)) {
            g_BattleTargetMode =
                g_BattleTargetMode == TARGET_MODE_ALL_PARTY ? TARGET_MODE_ALL_ENEMIES : TARGET_MODE_ALL_PARTY;
        }
        break;
    }
}

// Closes the menu and queues the action that has been put together.
// It returns nothing, but as a void function it compiles to other code.
static s32 BattleMenuConfirmAction(void) {
    s32 unit;

    BattlePlayMenuSound(MENU_SOUND_CURSOR);
    g_BattleMenuInputLocked = 1;
    g_BattleMenuModalWidgetId = WIDGET_NONE;
    if (g_BattleWidgetState[WIDGET_MANIPULATE] == WIDGET_STATE_OPEN) {
        unit = g_BattleManipulatedEnemy + NUM_PARTY;
        BattleMenuWidgetClose(WIDGET_MANIPULATE);
    }
    if (g_BattleWidgetState[WIDGET_MAGIC] == WIDGET_STATE_OPEN) {
        BattleMenuWidgetClose(WIDGET_MAGIC);
    }
    if (g_BattleWidgetState[WIDGET_ITEM] == WIDGET_STATE_OPEN) {
        BattleMenuWidgetClose(WIDGET_ITEM);
    }
    if (g_BattleWidgetState[WIDGET_SUMMON] == WIDGET_STATE_OPEN) {
        BattleMenuWidgetClose(WIDGET_SUMMON);
    }
    if (g_BattleWidgetState[WIDGET_ENEMY_SKILL] == WIDGET_STATE_OPEN) {
        BattleMenuWidgetClose(WIDGET_ENEMY_SKILL);
        // never true: the line above has changed the state
        if (g_BattleWidgetState[WIDGET_ENEMY_SKILL] == WIDGET_STATE_OPEN) {
            BattleMenuWidgetClose(WIDGET_ENEMY_SKILL);
        }
    }
    if (g_BattleWidgetState[WIDGET_COMMAND] == WIDGET_STATE_OPEN) {
        unit = g_BattleMenuPartySlot;
        BattleMenuWidgetClose(WIDGET_COMMAND);
    }
    if (g_BattleWidgetState[WIDGET_TARGET_COUNT] == WIDGET_STATE_OPEN) {
        BattleMenuWidgetClose(WIDGET_TARGET_COUNT);
    } else {
        g_BattleTargetCountActive = 0;
    }
    switch (g_BattleTargetMode) {
    case TARGET_MODE_ANY:
    case TARGET_MODE_PARTY:
    case TARGET_MODE_ENEMY:
        BattleQueuePendingAction(unit, g_BattleMenuCommandId, g_BattleMenuActionId, 1 << g_BattleTargetUnit,
                                 g_BattleTargetCountActive, g_BattleMenuListIndex);
        break;
    case TARGET_MODE_ALL:
        BattleQueuePendingAction(unit, g_BattleMenuCommandId, g_BattleMenuActionId, g_BattleTargetMask,
                                 g_BattleTargetCountActive, g_BattleMenuListIndex);
        break;
    case TARGET_MODE_ALL_PARTY:
        BattleQueuePendingAction(unit, g_BattleMenuCommandId, g_BattleMenuActionId,
                                 g_BattleTargetMask & PARTY_TEAM_MASK, g_BattleTargetCountActive,
                                 g_BattleMenuListIndex);
        break;
    case TARGET_MODE_ALL_ENEMIES:
        BattleQueuePendingAction(unit, g_BattleMenuCommandId, g_BattleMenuActionId,
                                 g_BattleTargetMask & ENEMY_UNIT_MASK, g_BattleTargetCountActive,
                                 g_BattleMenuListIndex);
        break;
    }
}

#define ITEM_AT_CURSOR items[table->rowOffset * 2 + (table->row * 2 + table->column)]

// One step of the menu: opens and closes widgets, lets the open ones handle the buttons, then does the
// picking of a target. Items are taken off the list as soon as their target is confirmed.
void BattleMenuUpdate(void) {
    BattleItemEntry* items;
    MenuTable* table;
    s16 i;

    table = &g_BattleMenuTables[g_BattleMenuPartySlot][BATTLE_TABLE_ITEM];
    items = g_BattleItemList;
    if (g_Pad0Keys & PAD_SQUARE) {
        g_BattleMenuInputLocked = 1;
    } else {
        g_BattleMenuInputLocked = 0;
    }
    g_BattleTargetMask = g_BattleData.targetableMask;
    for (i = 0; i < NUM_WIDGETS; i++) {
        switch (g_BattleWidgetState[i]) {
        case WIDGET_STATE_OPENING:
            BattleMenuWidgetGrow(i);
            break;
        case WIDGET_STATE_OPEN:
            g_BattleMenuWidgetUpdate[i]();
            break;
        case WIDGET_STATE_CLOSING:
            BattleMenuWidgetShrink(i);
            break;
        case WIDGET_STATE_CLOSED:
        case 4: // no such state, but without it the switch compiles to other code
            break;
        }
    }
    g_BattleTargetInvalid = 0;
    switch (g_BattleTargetMode & (TARGET_MODE_PARTY | TARGET_MODE_ENEMY)) {
    case TARGET_MODE_ANY:
        if (!g_BattleTargetMask) {
            g_BattleTargetInvalid = 1;
        }
        break;
    case TARGET_MODE_PARTY:
        if (!(g_BattleTargetMask & PARTY_TEAM_MASK)) {
            g_BattleTargetInvalid = 1;
        }
        break;
    case TARGET_MODE_ENEMY:
        if (!(g_BattleTargetMask & ENEMY_UNIT_MASK)) {
            g_BattleTargetInvalid = 1;
        }
        break;
    }
    if (g_BattleMenuModalWidgetId == WIDGET_STATUS) {
        if (!g_BattleMenuInputLocked) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                if (g_BattleMenuLocked || g_BattleTargetInvalid) {
                    BattlePlayMenuSound(MENU_SOUND_BAD);
                    g_BattleMenuInputLocked = 1;
                } else {
                    if (g_BattleMenuCommandId == CMD_ITEM) {
                        ITEM_AT_CURSOR.count--;
                        if (ITEM_AT_CURSOR.count == 0) {
                            ITEM_AT_CURSOR.id = ITEM_NONE;
                        }
                    }
                    BattleMenuConfirmAction();
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                BattlePlayMenuSound(MENU_SOUND_BACK);
                g_TargetCursorErase = 1;
                g_BattleMenuInputLocked = 1;
                g_BattleMenuModalWidgetId = g_BattleTargetReturnWidget;
                if (g_BattleWidgetState[WIDGET_TARGET_STATUS] != WIDGET_STATE_CLOSED) {
                    BattleMenuWidgetClose(WIDGET_TARGET_STATUS);
                }
            }
        }
        BattleMenuUpdateTarget();
    }
}

void BattleTargetCursorUpdate(OT_TYPE* ot) {
    if (g_BattleMenuModalWidgetId == WIDGET_STATUS) {
        BattleTargetCursorDrawOnUnit(ot, g_BattleTargetCursorUnit);
        return;
    }
    if (g_TargetCursorErase && CURSOR_ON_SCREEN(g_TargetCursorSavedX, g_TargetCursorSavedY)) {
        BattleTargetCursorRestoreBackground(ot, g_TargetCursorSavedX, g_TargetCursorSavedY);
    }
}

void BattleMenuInit(void) {
    g_BattleMenuFlag = 0;
    BattleMenuUpdateHpMpBars();
    g_BattlePrevLimitReadyMask = g_BattleData.limitReadyMask;
    g_BattleMenuResetPending = 1;
    g_BattleMenuModalWidgetId = WIDGET_NONE;
    BattleMenuCloseAllWidgets();
    DebugTextInit();
    // nothing has read the flag in between
    if (g_BattleMenuResetPending) {
        g_BattleMenuResetPending = 0;
    }
    g_BattlePaused = 0;
    g_SavemapBusy = 0;
    g_BattleMenuLimitReadyMask = g_BattleData.limitReadyMask;
}
