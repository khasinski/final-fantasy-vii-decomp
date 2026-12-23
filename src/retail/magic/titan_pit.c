//! PSYQ=3.3 CC1=2.6.3
#include "titan.h"
#include "titan_shards.h"

#define GROUND_VERTICES 101

extern SpriteRenderDesc g_MagicSpark;
extern SpriteAnim g_MagicSparkFrames;
extern SVECTOR g_MagicFlatVertices[GROUND_VERTICES];
extern MATRIX g_MagicGroundMatrix;
extern ModelRenderDesc g_MagicGround;
extern ModelRenderDesc g_MagicPit;

void LoadAverageShort12(SVECTOR* v0, SVECTOR* v1, long p0, long p1, SVECTOR* out);

#define RISE_FRAMES 10
#define WHOLE_FRAMES 15
#define FADE_STEP 99
#define GROUND_MATRIX ((MATRIX*)0x1F800000)

// One flash of dirt
void MagicDrawSpark(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -128);
    g_MagicSpark.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSparkFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Five sparks in a ring around the middle of the pit.
void MagicAddSparks(void) {
    VECTOR* world = (VECTOR*)0x1F800300;
    long* flag = (long*)0x1F800310;
    SVECTOR* pos = (SVECTOR*)0x1F800314;
    MagicSpriteEffect* spark;
    s32 radius;
    s32 angle;
    s32 i;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    pos->vy = 0;
    for (i = 0; i < 5; i++) {
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        radius = rand() % 1500 + 500;
        angle = rand() & 0xFFF;
        pos->vx = radius * rsin(angle) >> 12;
        pos->vz = radius * rcos(angle) >> 12;
        RotTrans(pos, world, flag);
        spark->pos.vx = world->vx;
        spark->pos.vy = world->vy;
        spark->pos.vz = world->vz;
        spark->scale = rand() % 20480 + 12288;
    }
}

// The ground swells, then a quarter of its stones comes loose in each of four frames; they fall back to the ground,
// stay there and fade.
void MagicBreakGround(void) {
    MATRIX* matrix = GROUND_MATRIX;
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    SVECTOR* vertices;
    s32 frame;
    s32 i;

    if (effect->frame == 0) {
        vertices = (SVECTOR*)(g_MagicStoneModel + 1);
        for (i = 0; i < GROUND_VERTICES; i++) {
            g_MagicFlatVertices[i] = vertices[i];
        }
        effect->velocity.vx = 0x1000;
        effect->velocity.vy = 0x500;
    }
    CompMatrix(&g_MagicView, &g_MagicGroundMatrix, matrix);
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    frame = effect->frame;
    if (frame < WHOLE_FRAMES) {
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);
        g_BattlePrim = BattleModelAddPrims(&g_MagicGround, g_cDb->ot, 12, g_BattlePrim);
    } else if ((frame -= WHOLE_FRAMES) < 60) {
        SetFarColor(0, 0, 0);
        g_BattlePrim = MagicAddBouncingShards(&g_MagicGround, g_cDb->ot, 12, g_BattlePrim, matrix, g_MagicStones);
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);
        g_BattlePrim = BattleModelAddPrims(&g_MagicPit, &g_cDb->ot[4095], 0, g_BattlePrim);
        BattleAddDrawModePrim(&g_cDb->ot[4095], BLEND_SUBTRACT);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < RISE_FRAMES) {
            effect->velocity.vx -= effect->velocity.vy;
            effect->velocity.vy -= 0x94;
            vertices = (SVECTOR*)(g_MagicStoneModel + 1);
            for (i = 0; i < GROUND_VERTICES; i++) {
                LoadAverageShort12(&g_MagicFlatVertices[i], &g_MagicStoneVertices[i], effect->velocity.vx,
                                   0x1000 - effect->velocity.vx, &vertices[i]);
            }
        } else if ((frame -= RISE_FRAMES) < 5) {
            // It stays raised.
        } else {
            frame -= 5;
            if (frame < 41) {
                MagicAddSparks();
            }
            if (frame < 4) {
                for (i = frame; i < STONES; i += 4) {
                    g_MagicStones[i].fade = FADE_STEP;
                }
            }
            for (i = 0; i < STONES; i++) {
                if (g_MagicStones[i].fade != 0) {
                    g_MagicStones[i].pos.vx += g_MagicStones[i].velocity.vx;
                    g_MagicStones[i].pos.vy += g_MagicStones[i].velocity.vy;
                    g_MagicStones[i].pos.vz += g_MagicStones[i].velocity.vz;
                    g_MagicStones[i].velocity.vy += 50;
                    g_MagicStones[i].rotation.vx += g_MagicStones[i].spin.vx;
                    g_MagicStones[i].rotation.vy += g_MagicStones[i].spin.vy;
                    g_MagicStones[i].rotation.vz += g_MagicStones[i].spin.vz;
                    if (g_MagicStones[i].fade < SHARD_FADE_END) {
                        g_MagicStones[i].fade += FADE_STEP;
                    }
                }
            }
        }
        effect->frame++;
    }
}
