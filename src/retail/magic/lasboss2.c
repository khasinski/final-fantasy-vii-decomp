//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 kind;
    s16 pad16;
    s16 scale;
    s16 level;
    s16 pad1C[2];
} MagicSceneEffect;

extern MagicSceneEffect g_BattleEffectSlots[];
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
