//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR origin; // turned to face the target. In a flash: its rotation
    s16 pad[3];
    s16 target;
    s16 pad2[2];
} MagicLightEffect;

extern MagicLightEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_MagicSavedModelFlags[NUM_BATTLE_ACTOR];

#ifndef LIGHT_FADE_IN
#define LIGHT_FADE_IN BattleFixedPointRampInit
#define LIGHT_FADE_OUT BattleFixedPointRampReconfigure
#endif

s32 BattleEffectRegister(void (*callback)(void));
void LIGHT_FADE_IN(s32 frames);
void LIGHT_FADE_OUT(s32 frames);
void BattleQueueTargetImpact(u32 target);
void BattlePlaySoundAtActor(s32 sound, s16 actor, s32 pan);
void MagicDrawImpactExact(void);
void MagicDrawImpact(void);

// Black out the stage around a flash, then hit the target.
void MagicUpdateLight(void) {
    MagicLightEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLightEffect* child;
    SVECTOR offset;
    MATRIX facing;
    s32 flag;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
            child->origin.vx = 0;
            child->origin.vy = ratan2(effect->origin.vx - effect->pos.vx, effect->origin.vz - effect->pos.vz);
            offset.vx = offset.vy = 0;
            offset.vz = 100;
            RotMatrixYXZ(&child->origin, &facing);
            facing.t[0] = facing.t[1] = facing.t[2] = 0;
            SetRotMatrix(&facing);
            SetTransMatrix(&facing);
            RotTransSV(&offset, &offset, &flag);
            child->pos.vx = effect->pos.vx + offset.vx;
            child->pos.vy = effect->pos.vy + offset.vy;
            child->pos.vz = effect->pos.vz + offset.vz;
        }
        if (effect->frame == 2) {
            g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
            g_BattleStageFade = 4096;
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                g_MagicSavedModelFlags[i] = g_BattleModels[i].specialFlags;
                g_BattleModels[i].specialFlags |= BATTLE_MODEL_INACTIVE;
            }
        }
        if (effect->frame == 4) {
            g_BattleStageFade = 0;
            LIGHT_FADE_IN(15);
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                g_BattleModels[i].specialFlags = g_MagicSavedModelFlags[i];
            }
        }
        if (effect->frame == 20) {
            LIGHT_FADE_OUT(15);
        }
        if (effect->frame == 30) {
            BattleQueueTargetImpact(effect->target);
            BattlePlaySoundAtActor(0x95, effect->target, AKAO_PAN_CENTER);
        }
        if (effect->frame > 30 && effect->frame < 35) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
                BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 1000 - 500;
                child->pos.vy += rand() % 1000 - 500;
                child->pos.vz += rand() % 1000 - 500;
            }
        }
        if (++effect->frame == 40) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
