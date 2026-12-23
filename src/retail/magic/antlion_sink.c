//! PSYQ=3.5
// antlion
#include "antlion.h"
#include "weapon_model.h"

extern AntlionEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicShadow;
extern AntlionShadowWork* g_MagicShadowWork;
extern SVECTOR g_MagicSinkRot;
extern AntlionSinkWork* g_MagicSinkWork;

// Keeps a model on the ground of the pit and draws its shadow, which the engine leaves out here.
void MagicUpdateSinkingModel(BattleModel* model, AntlionEffect* effect) {
    model->rootTrans.vy = effect->pos.vy + MagicGetPitHeight(&model->rootTrans);
    if (effect->specialFlags & BATTLE_MODEL_NO_SHADOW) {
        return;
    }
    g_MagicShadowWork->rot.vx = g_MagicShadowWork->rot.vy = g_MagicShadowWork->rot.vz = 0;
    RotMatrixYXZ(&g_MagicShadowWork->rot, &g_MagicShadowWork->mat);
    if (model->shadowOffsetZ == -1) {
        g_MagicShadowWork->mat.t[0] = g_MagicShadowWork->mat.t[1] = -effect->pos.vy;
        g_MagicShadowWork->mat.t[2] = 0;
    } else {
        g_MagicShadowWork->mat.t[0] = model->boneTransforms[0].trans.vx;
        g_MagicShadowWork->mat.t[1] = -effect->pos.vy;
        g_MagicShadowWork->mat.t[2] = model->boneTransforms[0].trans.vz + model->shadowOffsetZ;
    }
    g_MagicShadowWork->scale.vx = model->shadowScaleX;
    g_MagicShadowWork->scale.vy = 0;
    g_MagicShadowWork->scale.vz = model->shadowScaleZ;
    ScaleMatrix(&g_MagicShadowWork->mat, &g_MagicShadowWork->scale);
    CompMatrix(&model->stageMatrix, &g_MagicShadowWork->mat, &g_MagicShadowWork->mat);
    SetRotMatrix(&g_MagicShadowWork->mat);
    SetTransMatrix(&g_MagicShadowWork->mat);
    BattleAddDrawModePrim(&g_cDb->ot[0xFFF], 0x20);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShadow, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    BattleAddDrawModePrim(&g_cDb->ot[0xFFF], 0x40);
}

// Those who are not hit sink and come up again.
void MagicSinkTarget(void) {
    AntlionEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleModel* model = &g_BattleModels[effect->startFrame];
    s32 frame;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame == 0) {
            effect->pos = model->rootTrans;
            effect->specialFlags = model->specialFlags;
            model->specialFlags |= BATTLE_MODEL_NO_SHADOW;
        } else if (frame < 120) {
            MagicUpdateSinkingModel(model, effect);
            if (frame == 119) {
                model->rootTrans.vy = effect->pos.vy;
                model->specialFlags =
                    (model->specialFlags & ~(BATTLE_MODEL_NO_SHADOW | BATTLE_MODEL_HIDDEN)) |
                    (effect->specialFlags & (BATTLE_MODEL_NO_SHADOW | BATTLE_MODEL_HIDDEN));
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->frame++;
    }
}

// A target turns faster and faster on its way to the middle, fades to black and is gone.
void MagicSinkTargetAlt(void) {
    AntlionEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleModel* model = &g_BattleModels[effect->startFrame];
    BattleWeaponModel* weapon = &g_BattleWeaponModels[effect->startFrame];
    s32 frame;
    s32 time;
    s32 ease;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        effect->pos = model->rootTrans;
        effect->rot = model->rootRot;
        effect->specialFlags = model->specialFlags;
        model->specialFlags |= BATTLE_MODEL_NO_SHADOW;
    } else {
        time = frame;
        if (time < 90) {
            MagicUpdateSinkingModel(model, effect);
            if (time >= 15) {
                time -= 15;
                if (time < 60) {
                    if (time == 0) {
                        BattleQueueTargetImpact(effect->startFrame);
                    }
                    time = (time << 12) / 60;
                    ease = MagicEaseCamera(time, -767);
                    g_MagicSinkRot.vy += (time * 256) >> 12;
                    RotMatrix(&g_MagicSinkRot, &g_MagicSinkWork->mat);
                    g_MagicSinkWork->pos.vx = (effect->pos.vx * (0x1000 - ease)) >> 12;
                    g_MagicSinkWork->pos.vy = 0;
                    g_MagicSinkWork->pos.vz = ((effect->pos.vz - g_MagicPlace.t[2]) * (0x1000 - ease)) >> 12;
                    ApplyMatrixSV(&g_MagicSinkWork->mat, &g_MagicSinkWork->pos, &g_MagicSinkWork->turned);
                    model->rootTrans.vx = g_MagicSinkWork->turned.vx;
                    model->rootTrans.vz = g_MagicSinkWork->turned.vz + g_MagicPlace.t[2];
                    model->rootRot.vy += 256;
                } else {
                    time -= 60;
                    if (time < 15) {
                        model->colorR = model->colorG = model->colorB = 0;
                        time = (time << 12) / 15;
                        model->blendAlpha = time;
                        for (i = 0; i < model->numBones; i++) {
                            model->boneFlags[i] |= MODEL_SEMI_TRANS;
                        }
                        for (i = 0; i < weapon->numBones; i++) {
                            weapon->boneFlags[i] |= MODEL_SEMI_TRANS;
                        }
                        model->rootRot.vy += 256;
                    }
                }
            }
        } else {
            model->rootTrans = effect->pos;
            model->rootRot = effect->rot;
            model->specialFlags |= BATTLE_MODEL_INACTIVE;
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    effect->frame++;
}
