//! PSYQ=3.3 CC1=2.6.3

// A thunderstorm over all targets.
#define ROCK_FADE_STEP 1024
#define SPARK_SCALE 0x3000
#define GROUND_GROWTH 0x480
#include "bolt.h"

extern MATRIX g_MagicBoltMatrix;
extern SpriteAnim g_MagicScreenBoltFrames[2];
extern SpriteAnim g_MagicScreenBoltOtherFrames[2];
extern SpriteRenderDesc g_MagicScreenBolt;
extern MATRIX g_MagicScreenBoltMatrix;
extern s32 g_MagicTargets;
extern SVECTOR g_MagicTargetCenter;
extern u_long g_MagicTexture[];
extern u8 g_BattleHitActor;
extern u8 g_BattleEffectOnlyAction; // the texture is already loaded
extern u_long g_MagicPage[];

// One bolt of many. It fades in four frames and throws up sparkles the whole time.
void MagicDrawBolt(void) {
    SpriteRenderDesc bolt = {(SpriteAnim*)&g_MagicTexture[0x8030], {0x80, 0x80, 0x80, 0x2E}};
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR pos;
    s32 frame = effect->frame;
    s32 i;

    if (frame < 0) {
        g_MagicBoltMatrix.m[0][0] = 0;
    } else if (frame < 1) {
        g_MagicBoltMatrix.m[0][0] = 0x2500;
    } else {
        frame--;
        if (frame < 4) {
            g_MagicBoltMatrix.m[0][0] = 0x2500;
            bolt.color.r = bolt.color.g = bolt.color.b = 128 - frame * 32;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetMatrixPosition(&effect->pos, -500, &g_MagicBoltMatrix);
    SetRotMatrix(&g_MagicBoltMatrix);
    SetTransMatrix(&g_MagicBoltMatrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&bolt, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            pos.vx = effect->pos.vx + rand() % 1600 - 800;
            pos.vy = 0;
            pos.vz = effect->pos.vz + rand() % 1600 - 800;
            BattleSpawnSparkleEffect(&pos, 0x3000, 0x3000);
        }
        effect->frame++;
    }
}

#include "bolt_rock.c"

// Lightning over the whole screen. Four pictures, then the same four mirrored.
void MagicDrawScreenBolt(void) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame & 7;

    if (frame < 4) {
        g_MagicScreenBoltMatrix.m[0][0] = 0x1800;
    } else {
        frame -= 4;
        g_MagicScreenBoltMatrix.m[0][0] = -0x1800;
    }
    if (frame < 2) {
        g_MagicScreenBolt.frames = g_MagicScreenBoltFrames;
    } else {
        g_MagicScreenBolt.frames = g_MagicScreenBoltOtherFrames;
    }
    g_MagicScreenBolt.frameIndex = frame & 1;
    frame = effect->frame;
    if (frame < 4) {
        g_MagicScreenBolt.color.r = g_MagicScreenBolt.color.g = g_MagicScreenBolt.color.b = frame * 128 / 4;
    } else {
        frame -= 4;
        if (frame < 15) {
            g_MagicScreenBolt.color.r = g_MagicScreenBolt.color.g = g_MagicScreenBolt.color.b = 128;
        } else {
            frame -= 15;
            if (frame < 4) {
                g_MagicScreenBolt.color.r = g_MagicScreenBolt.color.g = g_MagicScreenBolt.color.b =
                    -(frame * 128) / 4 + 128;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicScreenBoltMatrix.t[2] = ReadGeomScreen() * 8;
    SetRotMatrix(&g_MagicScreenBoltMatrix);
    SetTransMatrix(&g_MagicScreenBoltMatrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicScreenBolt, &g_cDb->otFront[1], 3, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

#include "bolt_spark.c"
#include "bolt_ground.c"

// Five bolts around the targets, sparks on each of them and lightning over the screen.
void MagicUpdateBolt(void) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicBoltEffect* child;
    MagicBoltEffect* ground;
    MagicRockEffect* rock;
    s32 i;
    s32 target;
    SVECTOR unused[6]; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0;
        BattleFixedPointRampUpdateInit(0x800, 4);
    }
    if (effect->frame >= 6 && effect->frame < 26 && (effect->frame - 6) % 4 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBolt)];
        child->pos.vx = g_MagicTargetCenter.vx + rand() % 3000 * 2 - 3000;
        child->pos.vy = 0;
        child->pos.vz = g_MagicTargetCenter.vz + rand() % 1500 * 2 - 1500;
        for (i = 0; i < 3; i++) {
            rock = (MagicRockEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            rock->pos = child->pos;
            rock->velocity.vx = rand() % 200 - 100;
            rock->velocity.vy = -(rand() % 200 + 200);
            rock->velocity.vz = rand() % 200 - 100;
            rock->spin[0] = rand() % 10 - 5;
            rock->spin[1] = rand() % 20 - 10;
            rock->spin[2] = rand() % 40 - 20;
            rock->scale = rand() % 0x2400 + 0x400;
            rock->bounces = 0;
        }
        ground = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBoltGround)];
        ground->pos = child->pos;
    }
    if (effect->frame == 40) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 24 && effect->frame < 28) {
        for (i = 0; i < 1; i++) {
            for (target = 0; target < 10; target++) {
                if ((g_MagicTargets >> target) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBoltSpark)];
                    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &child->pos);
                    child->pos.vx += rand() % 2400 - 1200;
                    child->pos.vy += rand() % 2400 - 1200;
                    child->pos.vz += rand() % 2400 - 1200;
                }
            }
        }
    }
    if (effect->frame == 36) {
        BattleEffectRegister(MagicDrawScreenBolt);
    }
    if (effect->frame == 68) {
        BattleFixedPointRampUpdateInit(0, 4);
    }
    if (effect->frame == 68) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Only one page of its own: the texture is in VRAM by now, so its memory serves as the other.
void MagicFlipPage(void) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = effect->frame == 0 ? g_MagicPage : g_MagicTexture;
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targetMask, s32 caster) {
    MagicBoltEffect* effect;

    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targetMask;
    BattleEntityGetCenter(targetMask, &g_MagicTargetCenter);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBolt)];
    effect->caster = caster;
    effect->target = g_BattleHitActor;
    BattleAkaoCommand(0x20, 0x40, 0x56);
}
