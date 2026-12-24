//! PSYQ=3.3 CC1=2.6.3

#include "camera.h"

#ifdef CAM_DETACHED
extern MagicCameraEffect g_BattleDetachedSlots[];
s32 BattleDetachedRegister(void (*callback)(void));
#else
s32 BattleEffectRegister(void (*callback)(void));
#endif

// Starts a camera script. Its places are in the space of `scene`, or of the battle when that is NULL; `actor` is the
// one that the script calls actor 0.
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor) {
#ifdef CAM_DETACHED
    MagicCameraEffect* effect = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateCamera)];
#else
    MagicCameraEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateCamera)];
#endif

    effect->script = script;
    effect->scene = scene;
    effect->actor = actor;
}
