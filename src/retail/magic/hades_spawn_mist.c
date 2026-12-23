#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 pad0A;
    s16 vx;
    s16 vy;
    s16 vz;
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    s16 scaleX;
    s16 scaleY;
    s16 scaleZ;
    s16 pad1E;
} HadesMistEffect;

extern HadesMistEffect g_BattleEffectSlots[];

void MagicSpawnMist(void) {
    HadesMistEffect* slot;
    HadesMistEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 6) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFog)];
            child->rotX = 250;
            child->vz = 76;
            child->rotZ = 120;
            child->vx = 0;
            child->vy = 0;
            child->scaleX = 0;
            child->rotY = 0;
            child->scaleY = 157;

            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
            child->y = -110;
            child->vy = 190;
            child->rotX = -8;
            child->z = 0;
            child->x = 0;
            child->scaleX = 4;
            child->scaleZ = 0;

            for (i = 299; i >= 0; i--) {
                g_MagicParticles->u.mist[i].active = 0;
            }
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
