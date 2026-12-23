//! PSYQ=3.3 CC1=2.6.3
#include "lasboss2.h"

extern MATRIX g_MagicSceneMatrix;
extern SpriteRenderDesc g_MagicCloud;
extern SVECTOR g_MagicCloudRotation;
extern ModelRenderDesc g_MagicBlast;
extern SVECTOR g_MagicBlastRotation;
extern ModelRenderDesc g_MagicCore;
extern SVECTOR g_MagicCoreRotation;
extern SpriteRenderDesc g_MagicGlow;
extern SVECTOR g_MagicGlowRotation;
extern ModelRenderDesc g_MagicBubble;
extern SVECTOR g_MagicBubbleRotation;
extern ModelRenderDesc g_MagicBurst;
extern SVECTOR g_MagicBurstRotation;
extern ModelRenderDesc g_MagicFlash;
extern SVECTOR g_MagicFlashRotation;
extern SpriteRenderDesc g_MagicSwirl;
extern SVECTOR g_MagicSwirlRotation;
extern SpriteRenderDesc g_MagicSky;
extern SVECTOR g_MagicSkyRotation;
extern SpriteRenderDesc g_MagicGalaxy;
extern SVECTOR g_MagicGalaxyRotation;
extern SpriteRenderDesc g_MagicPlanet;
extern SVECTOR g_MagicPlanetRotation;
extern SpriteAnim* g_MagicCloudFrames[2];
extern SpriteAnim* g_MagicGlowFrames[2];
extern void* g_BattlePrim;

#ifdef RETAIL_JP
#define STAR_TOP 2500
#else
#define STAR_TOP 1500
#endif

#define PLAY_SOUND(op, sound)                                                                                          \
    g_AkaoCmd.opcode = op;                                                                                             \
    g_AkaoCmd.params[0] = 0x40;                                                                                        \
    g_AkaoCmd.params[1] = sound;                                                                                       \
    AkaoExec();
#define SET_POSITION(effect, x, y, z)                                                                                  \
    (effect)->pos.vx = x;                                                                                              \
    (effect)->pos.vy = y;                                                                                              \
    (effect)->pos.vz = z
#define SCENE_Y -300
#define SCENE_NEAR 4800
#define SCENE_FAR 5000

// Loads the pictures of the second part while the first one plays.
typedef struct {
    s16 pad0[6];
    u_long* buffer;
    s16 file;
} MagicLoadEvent;

extern MATRIX g_MagicStarView;
extern s8 g_BattleMenuLocked;
extern s16 g_MagicBurstIndex;
extern s16 g_MagicBurstX[];
extern s16 g_MagicSavedFlags[10];
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];


// The scene is drawn straight in front of the camera: the view plays no part.
MATRIX* MagicSetSceneMatrix(SVECTOR* pos, SVECTOR* rotation, s16 size) {
    VECTOR scale;

    RotMatrixYXZ(rotation, &g_MagicSceneMatrix);
    scale.vx = scale.vy = scale.vz = size;
    ScaleMatrix(&g_MagicSceneMatrix, &scale);
    g_MagicSceneMatrix.t[0] = pos->vx;
    g_MagicSceneMatrix.t[1] = pos->vy;
    g_MagicSceneMatrix.t[2] = pos->vz;
    SetRotMatrix(&g_MagicSceneMatrix);
    SetTransMatrix(&g_MagicSceneMatrix);
    return &g_MagicSceneMatrix;
}

void MagicDrawCloud(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicCloudRotation, 0x1000);
    g_MagicCloud.color.r = g_MagicCloud.color.g = g_MagicCloud.color.b = effect->level << 3;
    g_MagicCloud.frames = g_MagicCloudFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicCloud, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            effect->level++;
        }
        if (++effect->frame == 190) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBlast(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicBlastRotation, effect->frame * 1000);
    SetFarColor(0, 0, 0);
    g_MagicBlast.color = effect->frame * 273;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawCore(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicCoreRotation, rsin(effect->frame * 34) * 0x4000 >> 16);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCore, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawGlow(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicGlowRotation, 0x800 - effect->frame * 136);
    g_MagicGlow.frames = g_MagicGlowFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBubble(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicBubbleRotation, effect->scale);
    SetFarColor(0, 0, 0);
    g_MagicBubble.color = effect->level * 512;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            effect->scale += 128;
        }
        if (effect->frame >= 8) {
            effect->level++;
        }
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBurst(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicBurstRotation, effect->scale);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            effect->scale += 256;
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlash(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;
    s16 level;

    MagicSetSceneMatrix(&effect->pos, &g_MagicFlashRotation, effect->scale);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    level = effect->scale / 65;
    g_BattlePrim = BattleAddScreenFlash(level, level, level);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            effect->scale += 0x400;
        }
        if (effect->frame >= 32) {
            effect->scale -= 0x200;
        }
        if (++effect->frame == 64) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSwirl(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    g_MagicSwirlRotation.vz = effect->frame * effect->kind + effect->kind * 768;
    MagicSetSceneMatrix(&effect->pos, &g_MagicSwirlRotation, 0x2000);
    g_MagicSwirl.color.r = g_MagicSwirl.color.g = g_MagicSwirl.color.b = effect->level * 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSwirl, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            effect->level++;
        }
        if (++effect->frame == 160) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSky(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicSkyRotation, 0x2000);
    g_MagicSky.color.r = g_MagicSky.color.g = g_MagicSky.color.b = effect->level;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSky, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 88) {
            effect->level -= 2;
        }
        if (++effect->frame == 120) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawGalaxy(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    g_MagicGalaxyRotation.vz = -effect->frame * 6;
    MagicSetSceneMatrix(&effect->pos, &g_MagicGalaxyRotation, 0x3000);
    g_MagicGalaxy.color.r = g_MagicGalaxy.color.g = g_MagicGalaxy.color.b = effect->level;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGalaxy, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 88) {
            effect->level -= 2;
        }
        if (++effect->frame == 120) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawPlanet(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;

    MagicSetSceneMatrix(&effect->pos, &g_MagicPlanetRotation, 0x1800);
    g_MagicPlanet.color.r = g_MagicPlanet.color.g = g_MagicPlanet.color.b = effect->level;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPlanet, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 88) {
            effect->level -= 4;
        }
        if (++effect->frame == 120) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicAddStar(void) {
    s16 i;

    for (i = 0; i < STAR_COUNT; i++) {
        if (g_MagicStars[i].active == 0) {
            rand();
            g_MagicStars[i].active = 1;
            g_MagicStars[i].frame = 0;
            g_MagicStars[i].pos.vx = rand() % 3000 - 1500;
            g_MagicStars[i].pos.vy = rand() % 3000 - STAR_TOP;
            g_MagicStars[i].pos.vz = 12000;
#ifdef RETAIL_JP
            g_MagicStars[i].velocityX = 0;
            g_MagicStars[i].velocityY = 20;
#endif
            return;
        }
    }
}

// Stars rush towards the camera; four new ones in every frame.
void MagicDrawStars(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;
#ifndef RETAIL_JP
    s32 ox;
    s32 oy;
#endif
    s32 p;
    s32 flag;
    TILE_1* tile;
    s32 otz;
    s16 i;

#ifndef RETAIL_JP
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(160, 90);
#endif
    SetRotMatrix(&g_MagicStarView);
    SetTransMatrix(&g_MagicStarView);
    for (i = 0; i < STAR_COUNT; i++) {
        if (g_MagicStars[i].active == 1) {
            tile = g_MagicPrimBuffer;
            otz = RotTransPers(&g_MagicStars[i].pos, (u_long*)&tile->x0, &p, &flag);
            if (otz > 0) {
                SetTile1(tile);
                SetSemiTrans(tile, 1);
                tile->r0 = tile->g0 = tile->b0 = effect->level;
                AddPrim(&g_cDb->ot[otz >> 2], tile);
                g_MagicPrimBuffer = tile + 1;
            }
        }
    }
#ifndef RETAIL_JP
    SetGeomOffset(ox, oy);
#endif
    if (!g_BattlePaused) {
        for (i = 0; i < 4; i++) {
            MagicAddStar();
        }
        for (i = 0; i < STAR_COUNT; i++) {
            if (g_MagicStars[i].active != 0) {
#ifdef RETAIL_JP
                g_MagicStars[i].pos.vx += g_MagicStars[i].velocityX;
                g_MagicStars[i].pos.vy += g_MagicStars[i].velocityY;
#endif
                g_MagicStars[i].pos.vz -= 400;
                if (++g_MagicStars[i].frame == 30) {
                    g_MagicStars[i].active = 0;
                }
            }
        }
        if (effect->frame >= 88) {
            effect->level -= 4;
        }
        if (++effect->frame == 120) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The stage and all models are hidden while the sky gathers and bursts; then the flight through space.
void MagicUpdateScene(void) {
    MagicSceneEffect* effect = CURRENT_EFFECT;
    MagicSceneEffect* child;
    MagicLoadEvent* event;
    s16 i;
    SVECTOR unused[6];

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 10) {
        g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
            g_BattleModels[i].specialFlags |= BATTLE_MODEL_INACTIVE;
        }
        event = (MagicLoadEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
        event->file = 27;
        event->buffer = g_MagicTexture;
        if (effect->frame == 10) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCloud)];
            SET_POSITION(child, -1600, -800, SCENE_FAR);
            child->kind = 0;
            child->level = 0;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCloud)];
            SET_POSITION(child, 320, -1150, SCENE_FAR);
            child->kind = 1;
            child->level = 0;
        }
    }
    if (effect->frame == 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        SET_POSITION(child, 0, SCENE_Y, SCENE_NEAR);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCore)];
        SET_POSITION(child, 0, SCENE_Y, SCENE_NEAR);
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSwirl)];
            SET_POSITION(child, 0, SCENE_Y, SCENE_NEAR);
            child->kind = -(i * 4 + 8);
            child->level = 0;
        }
        PLAY_SOUND(AKAO_PLAY_SLOT2, 0x28F);
    }
    if (effect->frame >= 80 && effect->frame < 140 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        SET_POSITION(child, rand() % 400 - 200, rand() % 400 - 500, SCENE_NEAR);
        child->kind = rand() % 2;
    }
    if (effect->frame >= 120 && effect->frame < 160 && (s16)(effect->frame % 3) == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
        SET_POSITION(child, rand() % 800 - 400, rand() % 800 - 700, SCENE_NEAR);
        child->level = 0;
        child->scale = 0;
    }
    if (effect->frame >= 168 && effect->frame < 176 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        SET_POSITION(child, g_MagicBurstX[g_MagicBurstIndex++] - 600, rand() % 800 - 700, SCENE_NEAR);
        child->scale = 0;
    }
    if (effect->frame == 180) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        SET_POSITION(child, 0, SCENE_Y, SCENE_NEAR);
        child->scale = 0;
        PLAY_SOUND(AKAO_PLAY_SLOT2, 0x182);
    }
    if (effect->frame == 196) {
        BattleWaitCdrom();
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    if (effect->frame == 200) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSky)];
        SET_POSITION(child, 0, SCENE_Y, SCENE_FAR);
        child->level = 64;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGalaxy)];
        SET_POSITION(child, 0, SCENE_Y, SCENE_FAR);
        child->level = 64;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPlanet)];
        SET_POSITION(child, 50, -400, SCENE_NEAR);
        child->level = 128;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStars)];
        child->level = 128;
    }
    if (effect->frame == 245) {
        PLAY_SOUND(AKAO_PLAY_SLOT2, 0x145);
    }
    if (effect->frame == 320) {
        g_BattleStageHideFlags &= ~STAGE_HIDE_SCENE;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleModels[i].specialFlags = g_MagicSavedFlags[i];
            g_BattleModels[i].animControlFlags |= ANIM_CTRL_FADE_IN;
        }
        BattleFixedPointRampUpdateInit(0, 16);
    }
    if (effect->frame == 330) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 350) {
        g_BattleMenuLocked = 0;
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicSceneEffect* effect;
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateScene)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->targetPos);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 16);
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleModels[i].animControlFlags |= ANIM_CTRL_FADE_OUT;
    }
    for (i = 0; i < STAR_COUNT; i++) {
        g_MagicStars[i].active = 0;
    }
    PLAY_SOUND(AKAO_PLAY_SLOT1, 0x28C);
    g_BattleMenuLocked = 1;
}
