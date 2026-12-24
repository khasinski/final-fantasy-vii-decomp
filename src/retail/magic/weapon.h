#ifndef RETAIL_MAGIC_WEAPON_H
#define RETAIL_MAGIC_WEAPON_H

#include <common.h>

// Each weapon overlay has a contiguous run of entry points in file
// order. The selected resource and variant belong to that overlay.
extern s32* g_MagicWeaponResource; // the model
extern s32 g_MagicWeaponVariant;
void MagicStart(s32 targetMask, s32 caster);

#define WEAPON_ENTRY(index, variant)                                                                                   \
    extern s32 g_MagicWeaponResource##index[];                                                                         \
    void MagicWeapon##index(s32 targetMask, s32 caster) {                                                              \
        g_MagicWeaponResource = g_MagicWeaponResource##index;                                                          \
        g_MagicWeaponVariant = (variant);                                                                              \
        MagicStart(targetMask, caster);                                                                                \
    }

#endif
