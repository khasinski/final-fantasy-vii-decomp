//! PSYQ=3.3 CC1=2.6.3
#include "debucho.h"

extern SpriteRenderDesc g_MagicDust;
extern s32* g_MagicDustFrames[16];
extern TILE g_MagicFlash[2];
extern s32 g_MagicFlashIndex;
extern MATRIX g_MagicScene;
extern SVECTOR g_MagicSceneRotation;
extern s16 g_MagicCameraNear[];
extern s16 g_MagicCameraFar[];
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];
extern u8 g_BattleStageHideFlags;
extern SVECTOR g_BattleCameraPos;
extern SVECTOR g_BattleCameraTarget;

void MagicDrawShadow(void);
void MagicDrawRing(void);
void MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

void MagicDrawDust(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;

    MagicSetSpriteMatrix(&effect->pos, effect->size, 0);
    g_MagicDust.frames = g_MagicDustFrames[effect->frame];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= 16) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = (effect->velocity.vx * 15) >> 4;
        effect->velocity.vy = (effect->velocity.vy * 17) >> 4;
        effect->velocity.vz = (effect->velocity.vz * 15) >> 4;
    }
}

void MagicUpdateDust(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;
    MagicDebuchoEffect* dust;
    s32 angle;
    s32 speed;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 15; i++) {
        dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
        angle = rand() & 0xFFF;
        speed = rand() % 200 + 100;
        dust->pos.vx = (rsin(angle) * 3500) >> 12;
        dust->pos.vy = 0;
        dust->pos.vz = (rcos(angle) * 3500) >> 12;
        dust->velocity.vx = (speed * rsin(angle)) >> 12;
        dust->velocity.vy = -(rand() % 100 + 50);
        dust->velocity.vz = (speed * rcos(angle)) >> 12;
        dust->size = rand() % 0x4000 + 0x4000;
    }
    if (++effect->frame >= 6) {
        effect->startFrame = EFFECT_DONE;
    }
}

// The landing shakes the camera, less and less.
void MagicShakeCamera(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;
    s32 offset;

    if (g_BattlePaused) {
        return;
    }
    if (!(effect->frame & 1)) {
        offset = effect->frame * -500 / 30 + 500;
        g_BattleCameraTarget.vy -= offset;
        g_BattleCameraPos.vy -= offset;
    }
    if (++effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDropModel(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    g_BattleModels[EFFECT_MODEL].rootTrans.vy += 666;
    if (++effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawFlash(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;

    AddPrim(&g_cDb->ot[0xFFF], &g_MagicFlash[g_MagicFlashIndex]);
    g_MagicFlashIndex ^= 1;
    if (!g_BattlePaused) {
        if (++effect->frame >= 12) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateDebucho(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;
    EffectModelStartEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicScene, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame > 0) {
        frame--;
        if (frame < 15) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawShadow);
                BattleAkaoCommand(0x22, 0x40, 0x1FB, 0x1FC, 0x1FD);
            }
        } else if ((frame -= 15) < 15) {
            if (frame == 14) {
                event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                event->Pos.vx = 0;
                event->Pos.vy = -10000;
                event->Pos.vz = g_MagicScene.t[2];
                event->RotY = g_MagicSceneRotation.vy;
            }
        } else if ((frame -= 15) < 12) {
            if (frame == 0) {
                BattleEffectRegister(MagicDropModel);
                BattleEffectRegister(MagicDrawFlash);
            }
        } else if ((frame -= 12) < 48) {
            if (frame >= 3) {
                frame -= 3;
                if (frame < 30) {
                    if (frame == 0) {
                        BattleEffectRegister(MagicDrawRing);
                        BattleEffectRegister(MagicUpdateDust);
                        BattleEffectRegister(MagicShakeCamera);
                    }
                } else if ((frame -= 30) < 15) {
                    if (frame == 0) {
                        g_BattleModels[EFFECT_MODEL].colorR = g_BattleModels[EFFECT_MODEL].colorG =
                            g_BattleModels[EFFECT_MODEL].colorB = 0;
                        for (i = 0; i < g_BattleModels[EFFECT_MODEL].numBones; i++) {
                            g_BattleModels[EFFECT_MODEL].boneFlags[i] |= 8;
                        }
                    }
                    g_BattleModels[EFFECT_MODEL].blendAlpha = (frame << 12) / 15;
                    if (frame == 14) {
                        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                    }
                }
            }
        } else {
            for (i = 0; i < 10; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicSceneRotation.vy = 0x800;
    }
    g_MagicScene.t[2] = center.vz;
    RotMatrix(&g_MagicSceneRotation, &g_MagicScene);
    BattleEffectRegister(MagicUpdateDebucho);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraNear, &g_MagicScene, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraFar, &g_MagicScene, caster);
    }
    g_BattleStageHideFlags |= 8;
}
