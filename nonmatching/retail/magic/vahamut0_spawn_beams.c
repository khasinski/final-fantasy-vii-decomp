//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    s16 pad1C[2];
} Vahamut0BeamEffect;

extern Vahamut0BeamEffect g_BattleEffectSlots[];

void MagicSpawnBeams(void) {
    Vahamut0BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0BeamEffect* child;
    s32 rem;
    s32 angle;
    s32 speed;

    if (!g_BattlePaused) {
        rem = 0x800;
        while (rem >= 0x100) {
            rem -= 0x100;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeam)];
            child->rot.vx = 0;
            child->rot.vy = 0;
            angle = rand() & 0xFFF;
            child->rot.vz = angle;
            speed = rand() % 600 + 1400;
            child->vel.vx = (speed * rsin(angle)) >> 12;
            child->vel.vz = 0;
            child->pos.vx = 0;
            child->pos.vy = -10000;
            child->pos.vz = -10000;
            child->vel.vy = (-speed * rcos(angle)) >> 12;
        }
        slot->frame++;
        if (slot->frame >= 35) {
            slot->state = -1;
        }
    }
}
