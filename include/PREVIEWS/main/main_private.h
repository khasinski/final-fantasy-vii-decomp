#ifndef MAIN_PRIVATE_H
#define MAIN_PRIVATE_H

#include <game.h>
#include "main/sysmenu.h"

// g_VSyncRenderMode: what the VSync callback draws while a module loads
typedef enum {
    VSYNC_RENDER_NONE,
    VSYNC_RENDER_BG_FADE,
    VSYNC_RENDER_BATTLE,
    VSYNC_RENDER_SWIRL,
    VSYNC_RENDER_BATTLE_RESULT,
} VSyncRenderMode;

typedef enum {
    KERNEL_COMMAND,
    KERNEL_ATTACK,
    KERNEL_GROWTH,
    KERNEL_INIT,
    KERNEL_ITEM,
    KERNEL_WEAPON,
    KERNEL_ARMOR,
    KERNEL_ACCESSORY,
    KERNEL_MATERIA,
    KERNEL_DESC_COMMAND,
    KERNEL_DESC_MAGIC,
    KERNEL_DESC_ITEM,
    KERNEL_DESC_WEAPON,
    KERNEL_DESC_ARMOR,
    KERNEL_DESC_ACCESSORY,
    KERNEL_DESC_MATERIA,
    KERNEL_DESC_KEY_ITEM,
    KERNEL_NAME_COMMAND,
    KERNEL_NAME_MAGIC,
    KERNEL_NAME_ITEM,
    KERNEL_NAME_WEAPON,
    KERNEL_NAME_ARMOR,
    KERNEL_NAME_ACCESSORY,
    KERNEL_NAME_MATERIA,
    KERNEL_NAME_KEY_ITEM,
    KERNEL_TEXT_BATTLE,
    KERNEL_NAME_SUMMON,
} KernelID;

typedef enum {
    KERNEL_TEXT_DESC_COMMAND,
    KERNEL_TEXT_DESC_MAGIC,
    KERNEL_TEXT_DESC_ITEM,
    KERNEL_TEXT_DESC_WEAPON,
    KERNEL_TEXT_DESC_ARMOR,
    KERNEL_TEXT_DESC_ACCESSORY,
    KERNEL_TEXT_DESC_MATERIA,
    KERNEL_TEXT_DESC_KEY_ITEM,
    KERNEL_TEXT_NAME_COMMAND,
    KERNEL_TEXT_NAME_MAGIC,
    KERNEL_TEXT_NAME_ITEM,
    KERNEL_TEXT_NAME_WEAPON,
    KERNEL_TEXT_NAME_ARMOR,
    KERNEL_TEXT_NAME_ACCESSORY,
    KERNEL_TEXT_NAME_MATERIA,
    KERNEL_TEXT_NAME_KEY_ITEM,
    KERNEL_TEXT_BATTLE_MESSAGES,
    KERNEL_TEXT_NAME_SUMMON,
    KERNEL_TEXT_INVALID = 0xFF
} KernelTextBlockID;

extern u16 g_Pad0KeysPrev;
extern u16 g_Pad1KeysPrev;
extern u16 g_Pad1KeysPressed;
extern u16 g_Pad1KeysRepeat;
extern u16 g_Pad0BattleKeys;
extern u16 g_Pad0BattleKeysPrev;
extern u16 g_Pad0BattleKeysPressed;
extern u16 g_Pad0BattleKeysRepeat;
extern u16 g_Pad1BattleKeys;
extern u16 g_Pad1BattleKeysPrev;
extern u16 g_Pad1BattleKeysPressed;
extern u16 g_Pad1BattleKeysRepeat;

// How the menu shows a materia, see SysParseMateriaEquip
typedef enum {
    MATERIA_INFO_MAGIC = 1,
    MATERIA_INFO_SUMMON,
    MATERIA_INFO_COMMAND,
    MATERIA_INFO_STAT_PLUS,
    MATERIA_INFO_MASTER_COMMAND,
    MATERIA_INFO_MASTER_MAGIC,
    MATERIA_INFO_MASTER_SUMMON,
    MATERIA_INFO_ENEMY_SKILL,
    MATERIA_INFO_ENCOUNTER,
    MATERIA_INFO_FIELD_BONUS,
    MATERIA_INFO_MEGA_ALL,
    MATERIA_INFO_VALUE = 13,
    MATERIA_INFO_W_COMMAND,
    MATERIA_INFO_SUPPORT_COUNT,
    MATERIA_INFO_SUPPORT,
    MATERIA_INFO_HP_MP_SWAP,
    MATERIA_INFO_ABILITY,
    MATERIA_INFO_ATTACK_COMMAND,
} MateriaInfoType;

extern s32 g_MenuFiles[34];
extern s32 g_AvatarFiles[30];
extern s32 g_ClockUnits[6];           // seconds in ten hours, an hour, ten minutes ... a second
extern u8 g_MateriaRanks[92];         // value of each materia, the lowest is thrown away first
extern s32 g_LevelSnapshotCharIds[8]; // characters SnapshotPartyLevels looks at
extern u8 g_MateriaColors[];          // CLUT rows
extern u8 g_MateriaColorIndexes[];    // into g_MateriaColors, by materia type
// MenuTable.scrolling
enum { SCROLL_NONE, SCROLL_UP, SCROLL_DOWN };

// MenuTable.wrapModeX and wrapModeY
enum {
    WRAP_NONE, // stop at the edge; vertically, scroll the list
    WRAP_SAME, // back to the other end of the same row or column
    WRAP_NEXT, // horizontally, go on in the row above or below
};

// Kinds of SysGetPlayerBaseAttackDefense
enum { EQUIP_ATTACK, EQUIP_DEFENCE, EQUIP_MAGIC_ATTACK, EQUIP_MAGIC_DEFENCE };

typedef enum {
    MENU_LIST_CLOSED, // only the name of the open menu
    MENU_LIST_OPEN,
    MENU_LIST_CLOSING,
    MENU_LIST_FADE_IN_MENU,
    MENU_LIST_SWITCHING, // from one menu to another
    MENU_LIST_LEAVING_MENU,
    MENU_LIST_OPENING,
} MenuListState;

extern MenuListState g_PartyMenuListState;
extern s32 g_PartyMenuPreviousMenuId;
extern s32 g_PartyMenuListTransitionFactor;
extern s32 g_PartyMenuSelectedMenuId;

extern u16 g_MateriaLevelUpMasks[3];
extern u8 g_MagicSortPlaces[]; // group and position of each magic, for the menu order

extern s32 g_TutorialActive;

// Indexes of g_StatPercents; the first six are also the ones of g_StatBonuses
typedef enum {
    STAT_STRENGTH,
    STAT_VITALITY,
    STAT_MAGIC,
    STAT_SPIRIT,
    STAT_DEXTERITY,
    STAT_LUCK,
    STAT_ATTACK,
    STAT_DEFENCE,
    STAT_HP,
    STAT_MP,
    STAT_EXP,
    STAT_COVER,
    NUM_STATS,
} StatIndex;

// Percent added by materia and points added by equipment/materia live in materia.c (g_StatPercents/g_StatBonuses).

extern DISPENV g_MenuDispEnvs[2]; // active display environments (double-buffered)
extern s32 g_NextModuleLoc;       // LBA loc for SysLoadNextModule
extern u_long* g_NextModuleDst;   // RAM address for SysLoadNextModule
extern s32 g_NextModuleLen;       // byte length for SysLoadNextModule
extern s32 g_WorldBattleParams;   // battle asked for by the world map: scene id and flags
#define WORLD_BATTLE_PREEMPTIVE 0x80000000
#define WORLD_BATTLE_YUFFIE 0x40000000
#define WORLD_BATTLE_TIMER_FLAG 0x20000000
extern u8* g_MenuTutorial;

// Entry points of the modules loaded over each other
void BROM_Main(void);
void BATTLE_Main(void);
void FIELD_Init(void);
void FIELD_Main(void);
void MINI_Highway(void);
void MINI_Chocobo(void);
void MINI_Snobo(void);
void MINI_Snobo2(void);
void MINI_Condor(void);
u16 MINI_Submar(s32 stage);
void ENDING_Loop(s32 isEndCredits);
s32 DSCHANGE_WaitDiskLoop(s32 diskNo);
void DSCHANGE_GameOver(void);

void BattleActionQueueReset(void);

void SysFadeBgUpdate(void);
void SysBattleSwirlInit(void);
void SysBattleSwirlRender(void);
void SysMenuDrawBattleResult(void);
int SysLoadKernel(void);
void SysBattleModeReset(void);
void InputInit(void);
void SysLoadInitialSavemap(void);
void SysRunBattleModules(void);
void SysKernTextInit(void);
void SysLoadYamadaTable(void);
void SysUnpackKernel(void);
void SysUnpackWindow(void);
void SysMenuInit(void);
void SysMenuLoadPartyLimits(void);
void SetMem(s32 size);
#ifdef RETAIL_GAME
int HandleTitle(void);
void ENDING_SceaLoop(void);
s32 WORLD_Main(s32* source, s32* entrance, s32* flags, s32 preloadedModule);
#endif
void HandleNameMenu(s32 charId);
void HandlePartySelectMenu(s32 mode);
void HandleShopMenu(s32 shopId);
void HandleSaveMenu(void);
void HandleBackupCharacterMateria(s32 charId);
void HandleRestoreCharacterMateria(s32 charId);
void HandleStealAllMateria(void);
void HandleReturnStolenMateria(void);
void HandleUnequipCharacterMateria(s32 charId);
void HandleScalePartyHp(void);
void HandleMasterMateriaCheck(s32 kind);
void HandleAddMasterMateria(s32 kind);
void HandleLoadCoinTexture(void);
void SnapshotPartyLevels(void);
s32 SysMenuShow(u8* tutorial);

u16 SysGzipGetSize(void);
s32 SysGzipPackDecompressById(u8* src, void* dst, s32 type);
void SysLoadDrawSync(void);

ArmorRecord* SysGetArmorAddressById(s32 armorId);
void SysMenuSetPosAddWindow(s16 enabled, s16 x, s16 y); // PC: menu_setNotificationWindowPosition
u8* SysKernTextAlloc(s32 size);

void TutorialInit(u8* script);
void SysAddBattleEarnedItems(void);
s32 SysResultsExpUpdate(s32 finishAll);
#ifndef BATTLE_MENU_H
void SysMenuDrawTexturedRect(s16 x, s16 y, u8 u, u8 v, s16 w, s16 h, s16 clutY, s16 semiTrans);
#endif
extern s32 g_FFTextLetterOffset;
extern s32 g_FFTextNumberOffset;
s32 BattleCopyMessageWithArgs(u8* dst, const u8* src, const u16* args);
#endif
