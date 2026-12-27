#ifndef BATTLE_VERSION_H
#define BATTLE_VERSION_H

// PREVIEWS and the first Japanese release share the early battle rules. The US,
// International and PAL releases add the enemy markers and new animation opcodes.
#if defined(FF7_RETAIL) && !defined(RETAIL_JP)
#define BATTLE_POST_JP
// Special weapon formulas A4-A8 take the original attack power into account.
#define SCALED_WEAPON_POWER
#endif

#endif
