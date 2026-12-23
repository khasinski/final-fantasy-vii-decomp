//! PSYQ=3.3 CC1=2.6.3
#include "rmissile.h"

extern MagicMissileEffect g_BattleDetachedSlots[];

void MagicDrawBattleImpact(void);

#define WHIRL_EFFECT MagicMissileEffect
#define WHIRL_KEEP_FAR_COLOR
#include "energy_whirl.c"
