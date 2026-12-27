#ifndef BATTLE_MENU_WIDGETS_H
#define BATTLE_MENU_WIDGETS_H

// The three parallel tables in battle_menu.c select a callback by widget ID.

// Party status and command selection
void BattleMenuStatusInit(void);
void BattleMenuStatusUpdate(void);
void BattleMenuStatusClose(void);
void BattleMenuCommandInit(void);
void BattleMenuCommandUpdate(void);
void BattleMenuCommandClose(void);
void BattleMenuChangeInit(void);
void BattleMenuChangeUpdate(void);
void BattleMenuChangeClose(void);
void BattleMenuDefendInit(void);
void BattleMenuDefendUpdate(void);
void BattleMenuDefendClose(void);

// Action lists
void BattleMenuEnemySkillInit(void);
void BattleMenuEnemySkillUpdate(void);
void BattleMenuEnemySkillClose(void);
void BattleMenuItemInit(void);
void BattleMenuItemUpdate(void);
void BattleMenuItemClose(void);
void BattleMenuMagicInit(void);
void BattleMenuMagicUpdate(void);
void BattleMenuMagicClose(void);
void BattleMenuSummonInit(void);
void BattleMenuSummonUpdate(void);
void BattleMenuSummonClose(void);
void BattleMenuLimitInit(void);
void BattleMenuLimitUpdate(void);
void BattleMenuLimitClose(void);

// Target selection, enemy control and unused entries
void BattleMenuTargetCountInit(void);
void BattleMenuTargetCountUpdate(void);
void BattleMenuTargetCountClose(void);
void BattleMenuTargetStatusInit(void);
void BattleMenuTargetStatusUpdate(void);
void BattleMenuTargetStatusClose(void);
void BattleMenuManipulateInit(void);
void BattleMenuManipulateUpdate(void);
void BattleMenuManipulateClose(void);
void BattleMenuNullInit(void);
void BattleMenuNullUpdate(void);
void BattleMenuNullClose(void);

#endif
