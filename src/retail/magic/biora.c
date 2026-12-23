//! PSYQ=3.3 CC1=2.6.3
#include "biora.h"

#define BLOB_COUNT 4

typedef struct {
    s32 vertexSize; // bytes
    SVECTOR vertices[1];
} MagicBlobModel;

extern ModelRenderDesc g_MagicBlob;
extern MagicBlobModel* g_MagicBlobModels[BLOB_COUNT];
extern MagicBlobModel* g_MagicBlobShapes[BLOB_COUNT];
extern MATRIX g_MagicBlobMatrix;
extern SpriteRenderDesc g_MagicSplash;
extern SpriteRenderDesc g_MagicBubble;

void BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* matrix);

// A blob that swells, wobbles and shrinks. Its vertices sway around their resting places.
void MagicDrawBlob(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    SVECTOR* vertices;
    SVECTOR* shape;
    s32 frame;
    s32 count;
    s32 i;

    g_MagicBlobMatrix.m[0][0] = ((rsin((effect->frame + effect->startFrame * 3) * 273) * 80) >> 12) + 0x1000;
    g_MagicBlobMatrix.m[1][1] = ((rsin((effect->frame + effect->startFrame * 3) * 409) * 80) >> 12) + 0x1000;
    frame = effect->frame;
    if (frame < 5) {
        g_MagicBlobMatrix.m[0][0] = g_MagicBlobMatrix.m[0][0] * frame / 5;
        g_MagicBlobMatrix.m[1][1] = g_MagicBlobMatrix.m[1][1] * effect->frame / 5;
    } else if ((frame -= 5) < 20) {
    } else if ((frame -= 20) < 5) {
        g_MagicBlobMatrix.m[0][0] = g_MagicBlobMatrix.m[0][0] * (5 - frame) / 5;
        g_MagicBlobMatrix.m[1][1] = g_MagicBlobMatrix.m[1][1] * (5 - frame) / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    vertices = g_MagicBlobModels[effect->startFrame]->vertices;
    shape = g_MagicBlobShapes[effect->startFrame]->vertices;
    count = g_MagicBlobModels[effect->startFrame]->vertexSize / 8;
    for (i = 0; i < count; i++) {
        vertices[i].vx = shape[i].vx + ((rsin(i * 500 + effect->frame * 300) * 50) >> 12);
        vertices[i].vy = shape[i].vy + ((rcos(0) * 0) >> 12);
    }
    BattleSetMatrixPosition(&effect->pos, 0, &g_MagicBlobMatrix);
    SetRotMatrix(&g_MagicBlobMatrix);
    SetTransMatrix(&g_MagicBlobMatrix);
    g_MagicBlob.model = (s32*)g_MagicBlobModels[effect->startFrame];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlob, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSplash(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;

    g_MagicSplash.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBubble(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        *(s32*)&g_MagicBubble.color = 0x2C808080;
    } else if ((frame -= 10) < 10) {
        g_MagicBubble.color.cd = 0x2E;
        g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b = -(frame * 0x80) / 10 - 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}

void MagicUpdateBubbles(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    MagicBioraEffect* bubble;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % 4 == 0) {
        bubble = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
        bubble->pos.vx = effect->pos.vx + rand() % 2000 - 1000;
        bubble->pos.vy = 0;
        bubble->pos.vz = effect->pos.vz + rand() % 2000 - 1000;
        bubble->size = rand() % 1280 + 0x1000;
        bubble->speed = rand() % 50 + 50;
    }
    if (++effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdateBiora(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    MagicBioraEffect* child;
    s32 unused[2]; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < 8 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlob)];
        child->startFrame = effect->frame / 2;
        child->pos.vx = effect->pos.vx + rand() % 1600 - 800;
        child->pos.vy = effect->pos.vy + rand() % 1600 - 800;
        child->pos.vz = effect->pos.vz + rand() % 1600 - 800;
    }
    if (effect->frame >= 0 && effect->frame < 20 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
        child->pos.vx = effect->pos.vx + rand() % 1200 - 600;
        child->pos.vy = effect->pos.vy + rand() % 1200 - 600;
        child->pos.vz = effect->pos.vz + rand() % 1200 - 600;
        child->size = rand() % 4096 + 0x1000;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBubbles)];
        child->pos = effect->pos;
    }
    if (effect->frame == 20) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnBiora(s32 target, s32 caster) {
    MagicBioraEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBiora)];

    effect->target = target;
    effect->caster = caster;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x5A);
}
