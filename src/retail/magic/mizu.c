//! PSYQ=3.3 CC1=2.6.3
#include "jet.h"

#define DROPS_PER_FRAME 10

#ifdef RETAIL_JP
#define PATH_FRAMES 15
#else
#define PATH_FRAMES 20
#endif

extern SpriteRenderDesc g_MagicSplash;
extern SpriteAnim* g_MagicSplashFrames[2];

void MagicDrawSplash(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->picture == 0 ? 0x1800 : 0x2000, 0);
    g_MagicSplash.frameIndex = effect->frame;
    g_MagicSplash.color.r = g_MagicSplash.color.g = g_MagicSplash.color.b = 0x60;
    g_MagicSplash.frames = g_MagicSplashFrames[effect->picture];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicSplashFrames[effect->picture]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

#ifndef RETAIL_JP
void MagicDrawDrop(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;
    TILE_1* drop;
    long p;
    long flag;
    s32 depth;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    drop = g_MagicPrimBuffer;
    SetTile1(drop);
    drop->code = 0x6A; // TILE_1, semi-transparent
    depth = RotTransPers(&effect->pos, (long*)&drop->x0, &p, &flag);
    if (depth > 0) {
        drop->r0 = drop->g0 = drop->b0 = 0x80;
        AddPrim(&g_cDb->ot[depth >> 2], drop);
        g_MagicPrimBuffer = drop + 1;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx / 4;
        effect->velocity.vy -= effect->velocity.vy / 4;
        effect->velocity.vz -= effect->velocity.vz / 4;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
#endif

#include "jet.c"

void MagicUpdatePath(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;
    MagicJetEffect* child;
    SVECTOR rotation; // the original reserves this space
#ifndef RETAIL_JP
    SVECTOR speed;
#endif
    SVECTOR path;
    MATRIX matrix; // the original reserves this space
    s16 length;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawJet)];
        child->yaw = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        path.vx = child->velocity.vx = effect->velocity.vx - effect->pos.vx;
        path.vy = child->velocity.vy = effect->velocity.vy - effect->pos.vy;
        path.vz = child->velocity.vz = effect->velocity.vz - effect->pos.vz;
        length = SquareRoot0(path.vx * path.vx + path.vy * path.vy + path.vz * path.vz);
        child->length = (length << 12) / 2800;
    }
    if (effect->frame == 10) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 6 && effect->frame < 10) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1200 - 600;
            child->pos.vy += rand() % 1200 - 600;
            child->pos.vz += rand() % 1200 - 600;
            child->picture = 0;
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 600 - 300;
        child->pos.vy += rand() % 600 - 300;
        child->pos.vz += rand() % 600 - 300;
        child->picture = 1;
#ifndef RETAIL_JP
        for (i = 0; i < DROPS_PER_FRAME; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            speed.vx = 0;
            speed.vy = 0;
            speed.vz = rand() % 100 + 250;
            rotation.vx = rand();
            rotation.vy = rand();
            rotation.vz = 0;
            RotMatrix(&rotation, &matrix);
            ApplyMatrixSV(&matrix, &speed, &child->velocity);
        }
#endif
    }
    if (++effect->frame == PATH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
