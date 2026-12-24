#ifndef RETAIL_MAGIC_CAMERA_H
#define RETAIL_MAGIC_CAMERA_H

#include <common.h>
#include <battle/battle.h>

// Camera-specific view of the 32-byte battle effect slot.
typedef struct {
    s16 startFrame;
    s16 started; // 0 until the two paths are cleared
    SVECTOR pos;
    s16* script;
    MATRIX* scene; // NULL: the script uses the places of the battle
    s16 actor; // stands for actor 0 of the script
    u8 pad16[10];
} MagicCameraEffect;

extern MagicCameraEffect g_BattleEffectSlots[];
void MagicGetCameraAnchor(s32 actor, s32 part, MATRIX* scene, SVECTOR* pos);
void MagicUpdateCamera(void);
s32 MagicReadScriptValue(s16** script);
s32 MagicEaseCamera(s32 progress, s32 strength);

#endif
