//! PSYQ=3.3 CC1=2.6.3
#include "lasboss2.h"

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
extern u8 g_BattleStageHideFlags;
extern s8 g_BattleMenuLocked;
extern s16 g_MagicBurstIndex;
extern s16 g_MagicBurstX[];
extern s16 g_MagicSavedFlags[10];
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

void BattleWaitCdrom(void);
void MagicDrawCloud(void);
void MagicDrawBlast(void);
void MagicDrawCore(void);
void MagicDrawGlow(void);
void MagicDrawBubble(void);
void MagicDrawBurst(void);
void MagicDrawFlash(void);
void MagicDrawSwirl(void);
void MagicDrawSky(void);
void MagicDrawGalaxy(void);
void MagicDrawPlanet(void);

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
        g_BattleStageHideFlags |= 7;
        for (i = 0; i < 10; i++) {
            g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
            g_BattleModels[i].specialFlags |= 2;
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
        g_BattleStageHideFlags &= ~7;
        for (i = 0; i < 10; i++) {
            g_BattleModels[i].specialFlags = g_MagicSavedFlags[i];
            g_BattleModels[i].animControlFlags |= 4;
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
    for (i = 0; i < 10; i++) {
        g_BattleModels[i].animControlFlags |= 2;
    }
    for (i = 0; i < STAR_COUNT; i++) {
        g_MagicStars[i].active = 0;
    }
    PLAY_SOUND(AKAO_PLAY_SLOT1, 0x28C);
    g_BattleMenuLocked = 1;
}
