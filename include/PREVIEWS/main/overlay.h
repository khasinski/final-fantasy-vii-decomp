#ifndef MAIN_OVERLAY_H
#define MAIN_OVERLAY_H

#include "main/yamada.h"

// MAIN services used while entering and leaving a battle (BATINI, BATRES and BROM).
u8 SysGetRandomByteFromTable(void);
u8 SysGetRandomByteRange(s32 upperBound);

void SysResetObtainedMateria(void);
void SysMenuInitBattleResult(void);
void SysResultsExpInit(s32 absentMask);
void SysMenuTestLauncher(void);

#endif
