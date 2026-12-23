//! PSYQ=3.3 CC1=2.6.3
#include "erave.h"

#define RUN_FRAME 15 // the caster runs to the first target
#define ARRIVE_FRAME 21
#define ARRIVED_FRAME 24
#define RETURN_FRAME 114
#define RETURNED_FRAME 122
#define ATTACK_FRAMES 135
#define RED_LEVEL 48
#define RED_FADE_FRAMES 16
#define RED_END 119

// BattleTargetEffectSettings, with a signed damage
typedef struct {
    s16 damage;
    s16 pad2[5];
} MagicTargetResult;

extern u8 g_BattleTargetSlots[]; // targets in the order they are hit
extern MagicTargetResult g_BattleTargetEffects[];
extern MagicEraveEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];
extern s32 g_MagicTargets;
extern s32 g_MagicSource;
extern s32 g_MagicMoveFrames[HIT_COUNT];
extern s32 g_MagicHitFrames[HIT_COUNT];
extern s32 g_MagicFlickerFrames[];
extern s32 g_MagicSoundFrames[];
extern s32 g_MagicSounds[];
extern SVECTOR g_MagicSourcePos;
extern SVECTOR g_MagicNextPos; // pad: the yaw there
extern SVECTOR g_MagicStep;
extern SVECTOR g_MagicSavedPos;
extern SVECTOR g_MagicSavedRotation;

void MagicSelectPage(void);

// The place in front of a target.
s32 MagicFaceTarget(s32 index) {
    s32 target = g_BattleTargetSlots[index];
    s32 angle;
    s32 distance;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicNextPos);
    distance = ((g_BattleModels[g_MagicSource].collisionRadius * g_BattleModels[g_MagicSource].scale) >> 12) +
               ((g_BattleModels[target].collisionRadius * g_BattleModels[target].scale) >> 12);
    angle = g_BattleModels[target].defaultRotY;
    g_MagicNextPos.vx += (rsin(angle) * distance) >> 12;
    g_MagicNextPos.vz -= (rcos(angle) * distance) >> 12;
    g_MagicNextPos.pad = angle + 0x800;
    return target;
}

// The place next to a target on the way to it.
s32 MagicApproachTarget(s32 index) {
    s32 target = g_BattleTargetSlots[index];
    s32 angle;
    s32 yaw;
    s32 distance;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicNextPos);
    distance = ((g_BattleModels[g_MagicSource].collisionRadius * g_BattleModels[g_MagicSource].scale) >> 12) +
               ((g_BattleModels[target].collisionRadius * g_BattleModels[target].scale) >> 12);
    yaw = ratan2(g_BattleModels[target].rootTrans.vx - g_BattleModels[g_MagicSource].rootTrans.vx,
                 g_BattleModels[target].rootTrans.vz - g_BattleModels[g_MagicSource].rootTrans.vz);
    angle = 0x800 - yaw;
    g_MagicNextPos.vx -= (rsin(angle) * distance) >> 12;
    g_MagicNextPos.vz += (rcos(angle) * distance) >> 12;
    g_MagicNextPos.pad = yaw + 0x800;
    return target;
}

void MagicUpdateAttack(void) {
    MagicEraveEffect* effect = CURRENT_EFFECT;
    MagicEraveEffect* child;
    VECTOR direction;
    TargetSequenceEvent* event;
    u8 level;

    if (effect->frame <= 0) {
        level = 0;
    } else if (effect->frame < RED_FADE_FRAMES + 1) {
        level = effect->frame * (RED_LEVEL / RED_FADE_FRAMES);
    } else if (effect->frame >= RED_END) {
        level = RED_LEVEL - (effect->frame - RED_END) * (RED_LEVEL / RED_FADE_FRAMES);
    } else {
        level = RED_LEVEL;
    }
    g_BattlePrim = BattleAddScreenFlash(level, 0, 0);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicSavedPos = g_BattleModels[g_MagicSource].rootTrans;
        g_MagicSourcePos = g_MagicSavedPos;
        g_MagicSavedRotation = g_BattleModels[g_MagicSource].rootRot;
        effect->u.attack.target = MagicApproachTarget(effect->u.attack.hit);
        g_BattleModels[g_MagicSource].rootRot.vy = g_MagicNextPos.pad;
    } else if (effect->frame >= RUN_FRAME && effect->frame < ARRIVE_FRAME) {
        if (effect->frame == RUN_FRAME) {
            direction.vx = g_MagicNextPos.vx - g_MagicSourcePos.vx;
            direction.vy = 0;
            direction.vz = g_MagicNextPos.vz - g_MagicSourcePos.vz;
            VectorNormal(&direction, &direction);
            g_MagicStep.vx = (u32)(direction.vx * 25) >> 11;
            g_MagicStep.vz = (u32)(direction.vz * 25) >> 11;
        }
        g_MagicSourcePos.vx += g_MagicStep.vx;
        g_MagicSourcePos.vz += g_MagicStep.vz;
    } else if (effect->frame >= ARRIVE_FRAME && effect->frame < ARRIVED_FRAME) {
        if (effect->frame == ARRIVE_FRAME) {
            g_MagicStep.vx = (g_MagicNextPos.vx - g_MagicSourcePos.vx) / (ARRIVED_FRAME - ARRIVE_FRAME);
            g_MagicStep.vz = (g_MagicNextPos.vz - g_MagicSourcePos.vz) / (ARRIVED_FRAME - ARRIVE_FRAME);
        }
        g_MagicSourcePos.vx += g_MagicStep.vx;
        g_MagicSourcePos.vz += g_MagicStep.vz;
    } else if (effect->frame >= RETURN_FRAME && effect->frame < RETURNED_FRAME) {
        if (effect->frame == RETURN_FRAME) {
            g_MagicStep.vx = (g_MagicSavedPos.vx - g_MagicSourcePos.vx) / (RETURNED_FRAME - RETURN_FRAME);
            g_MagicStep.vz = (g_MagicSavedPos.vz - g_MagicSourcePos.vz) / (RETURNED_FRAME - RETURN_FRAME);
        }
        g_MagicSourcePos.vx += g_MagicStep.vx;
        g_MagicSourcePos.vz += g_MagicStep.vz;
    } else if (effect->frame >= RETURNED_FRAME && effect->frame < RETURNED_FRAME + 4) {
        g_MagicSourcePos = g_MagicSavedPos;
    }
    if (effect->frame == g_MagicMoveFrames[effect->u.attack.hit] && effect->u.attack.hit < HIT_COUNT) {
        effect->u.attack.target = MagicFaceTarget(effect->u.attack.hit);
        g_MagicSourcePos.vx = g_MagicNextPos.vx;
        g_MagicSourcePos.vz = g_MagicNextPos.vz;
        g_BattleModels[g_MagicSource].rootRot.vy = g_MagicNextPos.pad;
    }
    if (effect->frame == g_MagicHitFrames[effect->u.attack.hit] && effect->u.attack.hit < HIT_COUNT) {
        event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
        event->target = effect->u.attack.target;
        event->hit = effect->u.attack.hit;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHit)];
        BattleGetPartPosition(g_MagicSource, g_BattleModels[g_MagicSource].boneIndices[10], &child->pos);
        child->u.attack.target = effect->u.attack.hit;
        child->u.attack.hit = g_BattleTargetEffects[effect->u.attack.hit].damage;
        effect->u.attack.hit++;
    }
    if (effect->frame == g_MagicFlickerFrames[effect->u.attack.flicker]) {
        BattleSpawnPartFlickerEffect(g_MagicSource);
        effect->u.attack.flicker++;
    }
    if (effect->frame == g_MagicSoundFrames[effect->u.attack.sound]) {
        BattleGetPartPosition(g_MagicSource, g_BattleModels[g_MagicSource].boneIndices[10], &effect->pos);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos),
                          g_MagicSounds[effect->u.attack.sound]);
        effect->u.attack.sound++;
    }
    g_BattleModels[g_MagicSource].rootTrans = g_MagicSourcePos;
    if (effect->frame >= ATTACK_FRAMES) {
        g_BattleModels[g_MagicSource].rootTrans = g_MagicSavedPos;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAttack(void) {
    MagicEraveEffect* effect = CURRENT_EFFECT;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    effect->u.attack.flicker = 0;
    effect->u.attack.sound = 0;
    effect->u.attack.hit = 0;
}

void MagicStart(s32 targets, s32 source) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
    g_MagicSource = source;
}
