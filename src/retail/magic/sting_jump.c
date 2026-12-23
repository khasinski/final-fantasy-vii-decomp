//! PSYQ=3.6 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

#define SUBTRACT 0x20
#define JUMPERS 0x60 // the two that attack together
#define JUMP_START 5000
#define ACTOR_AWAY 4

typedef struct {
    s16 startFrame; // the actor, for those who move one
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 padE[9];
} MagicStingEffect;

extern MagicStingEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
extern MATRIX g_MagicScene;
extern SVECTOR g_MagicSceneAngles;
extern s32 g_MagicLandingDust; // every 256 make a cloud
extern s32 g_MagicLeavingDust;
extern s32 g_MagicFirstDust;
extern s32 g_MagicSecondDust;
extern u_long g_MagicTexture[];
extern s16 g_MagicCameraScript[];
extern u8 g_BattleMenuLocked;
extern u8 g_BattleCameraPlacement;

void* MagicAddGroundedPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* world, MATRIX* view);
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
void MagicDrawDust(void);
void MagicDrawPicture(void);
void MagicDrawSwirl(void);
void MagicSpawnShake(s32 strength, s32 rise, s32 hold, s32 fall);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

// The shadow of a unit: all its bones pressed on the ground.
void* MagicAddActor(s32 actor, u_long* ot, s32 shift, void* prim) {
    BattleModel* model = &g_BattleModels[actor];
    ModelRenderDesc desc;
    MATRIX matrix;
    s32 i;

    for (i = 0; i < model->numBones; i++) {
        if (model->boneModels[i] != NULL) {
            BattleComputeRelativeMatrix(&g_BattleWorldView.m, &model->boneTransforms[i].m, &matrix);
            desc.model = model->boneModels[i];
            desc.flags = 0x80;
            desc.uvOffset = 0;
            desc.color = 0;
            desc.tpage = SUBTRACT;
            desc.clut = model->clutOffset;
            prim = MagicAddGroundedPrims(&desc, ot, shift, prim, &matrix, &g_BattleWorldView.m);
        }
    }
    return prim;
}

// Returns what is left for the next frame.
s32 MagicAddDust(SVECTOR* pos, s32 count) {
    MagicStingEffect* dust;
    s32 angle;
    s32 radius;

    while (count >= 256) {
        angle = rand() & 0xFFF;
        radius = rand() % 500 + 300;
        dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
        dust->pos.vx = pos->vx + (rsin(angle) * radius >> 12);
        dust->pos.vy = 0;
        dust->pos.vz = pos->vz + (rcos(angle) * radius >> 12);
        dust->scale = rand() % 2048 + 6144;
        count -= 256;
    }
    return count;
}

void MagicDrawLanding(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            g_BattleModels[effect->startFrame].rootTrans.vy = JUMP_START;
            effect->frame++;
            return;
        }
        if (effect->frame < 15) {
            g_BattleModels[effect->startFrame].rootTrans.vy -= JUMP_START / 15;
            if (effect->frame == 14) {
                g_BattleModels[effect->startFrame].specialFlags &= ~ACTOR_AWAY;
                g_BattleModels[effect->startFrame].rootTrans.vy = 0;
            }
            g_MagicLandingDust += 256;
            g_MagicLandingDust = MagicAddDust(&g_BattleModels[effect->startFrame].rootTrans, g_MagicLandingDust);
        } else {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
    g_BattlePrim = MagicAddActor(effect->startFrame, g_cDb->ot, 12, g_BattlePrim);
}

void MagicDrawLeaving(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            g_BattleModels[effect->startFrame].specialFlags |= ACTOR_AWAY;
            effect->frame++;
            return;
        }
        if (effect->frame < 30) {
            g_BattleModels[effect->startFrame].rootTrans.vy += JUMP_START / 30;
            g_MagicLeavingDust += 256;
            g_MagicLeavingDust = MagicAddDust(&g_BattleModels[effect->startFrame].rootTrans, g_MagicLeavingDust);
        } else {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
    g_BattlePrim = MagicAddActor(effect->startFrame, g_cDb->ot, 12, g_BattlePrim);
}

void MagicStartLanding(s32 target, s32 arg) {
    g_BattleEffectSlots[BattleEffectRegister(MagicDrawLanding)].startFrame = target;
}

void MagicStartLeaving(s32 target, s32 arg) {
    g_BattleEffectSlots[BattleEffectRegister(MagicDrawLeaving)].startFrame = target;
}

void MagicUpdateFirstDust(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;
    MagicStingEffect* dust;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        g_MagicFirstDust += 512;
        while (g_MagicFirstDust >= 256) {
            angle = rand() & 0xFFF;
            radius = rand() % 500 + 500;
            dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            dust->pos.vx = effect->pos.vx + (rsin(angle) * radius >> 12);
            dust->pos.vy = 0;
            dust->pos.vz = effect->pos.vz + (rcos(angle) * radius >> 12);
            dust->scale = rand() % 4096 + 6144;
            g_MagicFirstDust -= 256;
        }
        effect->frame++;
        if (effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateSecondDust(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;
    MagicStingEffect* dust;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        g_MagicSecondDust += 256;
        while (g_MagicSecondDust >= 256) {
            angle = rand() & 0xFFF;
            radius = rand() % 500 + 500;
            dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            dust->pos.vx = effect->pos.vx + (rsin(angle) * radius >> 12);
            dust->pos.vy = 0;
            dust->pos.vz = effect->pos.vz + (rcos(angle) * radius >> 12);
            dust->scale = rand() % 4096 + 6144;
            g_MagicSecondDust -= 256;
        }
        effect->frame++;
        if (effect->frame >= 40) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateArrival(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;
    MagicStingEffect* dust;
    s32 frame;

    CompMatrix(&g_BattleWorldView.m, &g_MagicScene, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 1) {
            if (frame == 0) {
                MagicDrawPicture();
            }
        } else if ((frame -= 1) < 10) {
            if (frame == 0) {
                MagicSpawnShake(50, 0, 10, 0);
                dust = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFirstDust)];
                dust->pos.vx = 2500;
                dust->pos.vz = -3500;
                dust = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFirstDust)];
                dust->pos.vx = -2500;
                dust->pos.vz = -3500;
                BattleAkaoCommand(0x20, 0x40, 0x14C);
            }
        } else if ((frame -= 10) < 28) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawSwirl);
                MagicSpawnShake(20, 0, 28, 15);
            }
        } else if ((frame -= 28) < 15) {
            if (frame == 0) {
                MagicAnimationRegister(JUMPERS, 0, 0, MagicStartLanding);
                BattleAkaoCommand(0x20, 0x40, 0x152);
            }
        } else if ((frame -= 15) < 30) {
        } else {
            effect->startFrame = EFFECT_DONE;
            g_BattleMenuLocked = 0;
            g_BattleCameraPlacement = 1;
            return;
        }
        effect->frame++;
    }
}

void MagicUpdateDeparture(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;
    MagicStingEffect* dust;

    CompMatrix(&g_BattleWorldView.m, &g_MagicScene, &g_MagicView);
    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            MagicSpawnShake(20, 0, 30, 10);
            dust = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSecondDust)];
            dust->pos.vx = 2500;
            dust->pos.vz = -3500;
            dust = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSecondDust)];
            dust->pos.vx = -2500;
            dust->pos.vz = -3500;
            MagicAnimationRegister(JUMPERS, 0, 0, MagicStartLeaving);
            BattleAkaoCommand(0x20, 0x40, 0x278);
        }
        if (effect->frame >= 46) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->frame++;
        }
    }
}

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    RotMatrixYXZ(&g_MagicSceneAngles, &g_MagicScene);
    rand();
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicScene, caster);
    BattleEffectRegister(MagicUpdateArrival);
    g_BattleMenuLocked = 1;
}

void MagicStartReturn(void) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    RotMatrixYXZ(&g_MagicSceneAngles, &g_MagicScene);
    BattleEffectRegister(MagicUpdateDeparture);
}
