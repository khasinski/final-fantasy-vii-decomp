//! PSYQ=3.3 CC1=2.6.3

#include "hado.h"

#ifndef HADO_FRAMES
#define HADO_FRAMES 75
#endif

#ifndef HADO_LAUNCH_SOUND
#define HADO_LAUNCH_SOUND 0x176
#endif

#ifdef HADO_LATE_AIM
#define HADO_FIRST_FRAME 4 // the caster has raised its hands
#else
#define HADO_FIRST_FRAME 0
#endif

// Gather the energy, launch the volley on frame 20, scatter sparks off the targets
// as it reaches them and shake the camera until the end.
void MagicUpdateHado(void) {
    MagicHadoEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicHadoEffect* child;
    SVECTOR offset;
    SVECTOR rotation;
    MATRIX m;
    s32 flag;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == HADO_FIRST_FRAME) {
#ifdef HADO_LATE_AIM
            BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[8], &effect->pos);
            offset.vx = g_MagicCenter.vx - effect->pos.vx;
            offset.vy = g_MagicCenter.vy - effect->pos.vy;
            offset.vz = g_MagicCenter.vz - effect->pos.vz;
            BattleMatrixFromDirection(&offset, &g_MagicBurstBasis);
            VectorNormalSS(&offset, &offset);
            effect->velocity.vx = (offset.vx * 600) >> 12;
            effect->velocity.vy = (offset.vy * 600) >> 12;
            effect->velocity.vz = (offset.vz * 600) >> 12;
#endif
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            BattlePlaySoundAtActor(0x174, effect->caster, 0x40);
        }
        if (effect->frame == 20) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPlume)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawVolley)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = effect->velocity.vx;
            child->velocity.vy = effect->velocity.vy;
            child->velocity.vz = effect->velocity.vz;
            BattlePlaySoundAtActor(HADO_LAUNCH_SOUND, effect->caster, 0x40);
            if (effect->frame == 20) {
                BattleEffectRegister(MagicDrawFlare);
            }
        }
        if (effect->frame == 54) {
            BattleFixedPointRampUpdateInit(0, 16);
        }
        if (effect->frame >= 37 && effect->frame < 44) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawDrift)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    offset.vy = 80;
                    offset.vx = offset.vz = 0;
                    rotation.vx = rand() % 4096;
                    rotation.vz = rand() % 4096;
                    rotation.vy = 0;
                    RotMatrixYXZ(&rotation, &m);
                    m.t[0] = m.t[1] = m.t[2] = 0;
                    SetRotMatrix(&m);
                    SetTransMatrix(&m);
                    RotTransSV(&offset, &child->velocity, &flag);
                }
            }
        }
        if (effect->frame == 40) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
#ifndef HADO_LATE_AIM
            BattlePlaySoundAtActor(0xFA, -1, 0x40);
#endif
        }
        if (effect->frame >= 21) {
            g_BattleCameraTarget.vy += 16 - effect->frame % 2 * 32;
        }
        if (++effect->frame == HADO_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
