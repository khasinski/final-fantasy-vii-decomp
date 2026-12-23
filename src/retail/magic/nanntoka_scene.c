//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"


extern s32 g_MagicPlanetModel[];
extern s32* g_MagicRockModels[];
extern s32 g_MagicCloudModel[];
extern s32 g_MagicStarModel[];

void MagicDrawBreak(void);
void MagicCopyScreen(s32 otz);

void MagicDrawPlanet(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicPlanetEffect* effect = &CURRENT_EFFECT->planet;

    angles.vx = 0x400;
    angles.vy = effect->angle;
    angles.vz = 0;
    RotMatrixYXZ(&angles, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicPlanetModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 135) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->pos.vx < 0) {
            effect->pos.vx += 2;
        }
        effect->pos.vy -= 3;
        effect->pos.vz += 80;
        if (effect->frame < 60) {
            effect->angle += effect->turn;
        }
        effect->frame++;
    }
}

void MagicDrawRock(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicRockEffect* effect = &CURRENT_EFFECT->rock;

    angles.vx = effect->pitch;
    angles.vy = effect->yaw;
    angles.vz = 0;
    RotMatrix(&angles, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicRockModels[effect->model];
    SCRATCH_MODEL->flags = 0;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 65) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->pitch += effect->pitchTurn;
        effect->yaw += effect->yawTurn;
        effect->frame++;
    }
}

void MagicDrawCloud(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicCloudEffect* effect = &CURRENT_EFFECT->cloud;

    angles.vx = 0;
    angles.vy = effect->yaw;
    angles.vz = effect->roll;
    RotMatrix(&angles, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicCloudModel;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x30;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 201) {
        effect->startFrame = EFFECT_DONE;
        if (g_MagicCloudsLeft != 0) {
            BattleEffectRegister(MagicDrawBreak);
            g_MagicCloudsLeft = 0;
            MagicCopyScreen(6);
        }
    }
    if (!g_BattlePaused) {
        effect->roll += effect->rollTurn;
        effect->yaw += effect->yawTurn;
        effect->frame++;
    }
}

// Grows for 20 frames and shrinks again after the 30th.
void MagicDrawStar(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicStarEffect* effect = &CURRENT_EFFECT->star;

    angles.vx = 0;
    angles.vy = 0;
    angles.vz = 0;
    RotMatrix(&angles, &matrix);
    matrix.t[0] = -170;
    matrix.t[1] = -130;
    matrix.t[2] = 0x200;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicStarModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 50) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 20) {
            effect->scale += effect->growth;
        }
        if (effect->frame == 30) {
            effect->growth = effect->scale / 20;
        }
        if (effect->frame >= 31) {
            effect->scale -= effect->growth;
        }
        effect->frame++;
    }
}

// The course of the attack: the light, then space with its clouds, rocks and the planet, and back to the battle.
void MagicUpdateScene(void) {
    MagicSceneEffect* effect = &CURRENT_EFFECT->scene;
    MagicPart* part;
    s32 i;

    if (!g_BattlePaused) {
        switch (effect->step) {
        case 0:
            part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
            part->star.scale = 0;
            part->star.growth = 163;
            effect->step++;
            break;
        case 1:
            if (effect->frame == 23) {
                g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    g_BattleModels[i].specialFlags |= BATTLE_MODEL_INACTIVE;
                }
            }
            if (effect->frame == 24) {
                part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCloud)];
                part->cloud.pos.vx = 0;
                part->cloud.pos.vy = -1140;
                part->cloud.pos.vz = 19400;
                part->cloud.roll = 0x100;
                part->cloud.rollTurn = 4;
                part->cloud.yaw = 0;
                part->cloud.yawTurn = 6;
                part->cloud.scale = 0xE66;
                part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCloud)];
                part->cloud.pos.vx = 0;
                part->cloud.pos.vy = -1120;
                part->cloud.pos.vz = 19100;
                part->cloud.roll = 0;
                part->cloud.rollTurn = 3;
                part->cloud.yaw = 0;
                part->cloud.yawTurn = 4;
                part->cloud.scale = 0xD99;
                effect->step++;
            }
            break;
        case 2:
            if (effect->frame == 34) {
                part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
                part->rock.pos.vx = -1300;
                part->rock.pos.vy = 100;
                part->rock.pos.vz = 2000;
                part->rock.velocity.vx = 63;
                part->rock.velocity.vy = -11;
                part->rock.velocity.vz = -34;
                part->rock.pitch = 0;
                part->rock.pitchTurn = 32;
                part->rock.yaw = 0;
                part->rock.yawTurn = 24;
                part->rock.scale = 0x200;
                part->rock.model = 0;
            }
            if (effect->frame == 35) {
                part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
                part->rock.pos.vx = -1300;
                part->rock.pos.vy = -100;
                part->rock.pos.vz = 2200;
                part->rock.velocity.vx = 52;
                part->rock.velocity.vy = 3;
                part->rock.velocity.vz = -64;
                part->rock.pitch = 0;
                part->rock.pitchTurn = 20;
                part->rock.yaw = 0;
                part->rock.yawTurn = 38;
                part->rock.scale = 500;
                part->rock.model = 1;
            }
            if (effect->frame == 37) {
                part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
                part->rock.pos.vx = 1300;
                part->rock.pos.vy = 80;
                part->rock.pos.vz = 1800;
                part->rock.velocity.vx = -39;
                part->rock.velocity.vy = -4;
                part->rock.velocity.vz = -22;
                part->rock.pitch = 0;
                part->rock.pitchTurn = 28;
                part->rock.yaw = 0;
                part->rock.yawTurn = 36;
                part->rock.scale = 409;
                part->rock.model = 2;
                effect->step++;
            }
            break;
        case 3:
            if (effect->frame == 90) {
                part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPlanet)];
                part->planet.pos.vx = -200;
                part->planet.pos.vy = -40;
                part->planet.pos.vz = 0x200;
                part->planet.angle = -0x400;
                part->planet.turn = 17;
                part->planet.scale = 0xB60;
                effect->step++;
            }
            break;
        case 4:
            if (effect->frame == 225) {
                g_BattleStageHideFlags &= (u8)~STAGE_HIDE_SCENE;
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    g_BattleModels[i].specialFlags &= ~BATTLE_MODEL_INACTIVE;
                }
                effect->step++;
            }
            break;
        case 5:
            break;
        }
        if (effect->frame == 250) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((1 << i) & g_MagicHitTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        if (effect->frame >= 255) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
