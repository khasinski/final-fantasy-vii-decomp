//! PSYQ=3.3 CC1=2.6.3
#include "gaisei.h"

extern SpriteRenderDesc g_MagicSmoke;
extern SpriteAnim* g_MagicSmokeAnims[2];
extern SVECTOR g_MagicBlastAngles;
extern ModelRenderDesc g_MagicBlast;
extern SVECTOR g_MagicGlowAngles;
extern ModelRenderDesc g_MagicGlow;
extern SVECTOR g_MagicRestPositions[ACTOR_COUNT];

void MagicDrawSmoke(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSmoke.frames = g_MagicSmokeAnims[effect->type];
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->velocity.vx -= effect->velocity.vx / 16;
        effect->velocity.vy -= effect->velocity.vy / 16;
        effect->velocity.vz -= effect->velocity.vz / 16;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame >= g_MagicSmokeAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The meteor itself isn't drawn, only the smoke and the debris it leaves.
void MagicUpdateMeteor(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicMeteorEffect* child;
    s16 angle;

    if (g_BattlePaused) {
        return;
    }
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
    child->pos.vx = effect->pos.vx;
    child->pos.vy = effect->pos.vy;
    child->pos.vz = effect->pos.vz;
    child->velocity.vx = 0;
    child->velocity.vy = 0;
    child->velocity.vz = 0;
    child->type = 0;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
    child->pos.vx = effect->pos.vx;
    child->pos.vy = effect->pos.vy;
    child->pos.vz = effect->pos.vz;
    child->velocity.vx = 0;
    child->velocity.vy = -50;
    child->velocity.vz = 0;
    child->type = 1;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
    child->pos.vx = effect->pos.vx;
    child->pos.vz = effect->pos.vz;
    child->pos.vy = 0;
    angle = rand() % 0x1000;
    child->velocity.vx = rcos(angle) * 100 >> 12;
    child->velocity.vz = rsin(angle) * 100 >> 12;
    child->velocity.vy = -rand() % 200 - 100;
    child->type = rand() % 3;
    effect->frame++;
    if (effect->frame == FLIGHT_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawBlast(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicBlastAngles, &world);
    scale.vx = scale.vy = scale.vz = effect->frame * 1000;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBlast.color = effect->frame * 0x100;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawGlow(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicGlowAngles, &world);
    scale.vx = scale.vy = scale.vz = 0x4000 - effect->frame * 1000;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicGlow.color = effect->frame * 0x100;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// An actor thrown up with the ground falls back to its place.
void MagicUpdateFall(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        g_BattleModels[effect->slot].rootTrans.vy += effect->velocity.vy;
        effect->velocity.vy += 10;
        if (g_MagicRestPositions[effect->slot].vy <= g_BattleModels[effect->slot].rootTrans.vy) {
            g_BattleModels[effect->slot].rootTrans.vy = g_MagicRestPositions[effect->slot].vy;
            if ((g_MagicTargets >> effect->slot) & 1) {
                BattleQueueTargetImpact(effect->slot);
                BattlePlaySoundAtActor(0x149, effect->slot, 0x40);
            }
            effect->startFrame = EFFECT_DONE;
        }
    }
}
