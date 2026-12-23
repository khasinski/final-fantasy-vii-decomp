//! PSYQ=3.3 CC1=2.6.3
#include "yami.h"

#define FINS_START 10
#define FIN_FRAMES 10 // models from the folded to the unfolded fins
#define LAUNCH_FRAMES 20
#define MISSILE_FRAMES 33
#define EXHAUST_PUFFS 12
#define DUST_COUNT 10
#define BURST_PUFFS 16
#define IMPACT_COUNT 3

extern VECTOR g_MagicMissileScale;
extern ModelRenderDesc g_MagicMissile;
extern s32* g_MagicMissileModels[FIN_FRAMES];
extern SpriteRenderDesc g_MagicFlame;
extern s32 g_MagicFlameFrameCount; // of its animation
extern SpriteRenderDesc g_MagicExhaust;

// A missile flies up from the caster, slowly while it unfolds its four fins, then fast and with its exhaust behind it.
void MagicDrawMissile(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    SVECTOR pos;
    SVECTOR spot;
    SVECTOR step;
    s32 flag;
    s32 p;
    MagicDarkEffect* effect = CURRENT_EFFECT;
    TILE_1* tile;
    s32 otz;
    s16 index;
    s16 i;

    rotation.vx = -0x400;
    rotation.vy = -0x400;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    RotMatrixY(effect->angle, &matrix);
    ScaleMatrix(&matrix, &g_MagicMissileScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (effect->frame < FINS_START) {
        index = 0;
    } else if (effect->frame < FINS_START + FIN_FRAMES - 1) {
        index = effect->frame - FINS_START;
    } else {
        index = FIN_FRAMES - 1;
    }
    g_MagicMissile.model = g_MagicMissileModels[index];
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMissile, g_cDb->ot, 12, g_MagicPrimBuffer);

    rotation.vy = effect->angle;
    rotation.vx = rotation.vz = 0;
    pos.vx = pos.vy = 0;
    pos.vz = -100;
    RotMatrixYXZ(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTransSV(&pos, &pos, &flag);
    BattleSetBillboardMatrix(&pos, 0x2000, 0);
    g_MagicFlame.frameIndex = effect->frame % g_MagicFlameFrameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);

    if (effect->frame >= LAUNCH_FRAMES) {
        spot.vx = pos.vx;
        spot.vy = pos.vy;
        spot.vz = pos.vz;
        step.vx = -rsin(effect->angle) * (effect->frame % 2 * 100 + 100) >> 12;
        step.vz = -rcos(effect->angle) * (effect->frame % 2 * 100 + 100) >> 12;
        for (i = 0; i < EXHAUST_PUFFS; i++) {
            BattleSetBillboardMatrix(&spot, 0x2000, 0);
            g_MagicExhaust.frameIndex = i >> 1;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicExhaust, g_cDb->ot, 12, g_MagicPrimBuffer);
            spot.vx += step.vx;
            spot.vz += step.vz;
        }
    }
    if (!g_BattlePaused) {
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        for (i = 0; i < DUST_COUNT; i++) {
            spot.vx = pos.vx + rand() % 400 - 200;
            spot.vy = pos.vy + rand() % 400 - 200;
            spot.vz = pos.vz + rand() % 400 - 200;
            tile = (TILE_1*)g_MagicPrimBuffer;
            SetTile1(tile);
            tile->code = 0x6A;
            otz = RotTransPers(&spot, (s32*)&tile->x0, &p, &flag);
            if (otz > 0) {
                setRGB0(tile, 0x80, 0x40, 0x20);
                AddPrim(&g_cDb->ot[otz >> 2], tile);
                g_MagicPrimBuffer = tile + 1;
            }
        }
        if (effect->frame < LAUNCH_FRAMES) {
            effect->pos.vx += effect->velocity.vx >> 3;
            effect->pos.vy += (effect->velocity.vy >> 3) + effect->rise;
            effect->rise--;
            effect->pos.vz += effect->velocity.vz >> 3;
        }
        if (effect->frame >= LAUNCH_FRAMES) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy - 10;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame == MISSILE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Launches the missile; where it ends it explodes into dark puffs that fly in all directions.
void MagicUpdatePath(void) {
    MagicDarkEffect* effect = CURRENT_EFFECT;
    MagicDarkEffect* child;
    SVECTOR unused; // the original reserves this space
    SVECTOR velocity;
    SVECTOR rotation;
    MATRIX matrix;
    s32 flag;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMissile)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 15;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 15;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 15;
        child->rise = 20;
    }
    if (effect->frame == 35) {
        for (i = 0; i < BURST_PUFFS; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = effect->velocity.vy;
            child->pos.vz = effect->velocity.vz;
            angle = rand() % 4096;
            velocity.vx = rcos(angle) * 60 >> 12;
            velocity.vy = rsin(angle) * 60 >> 12;
            velocity.vz = 0;
            rotation.vx = rotation.vz = 0;
            rotation.vy = i << 8;
            RotMatrixYXZ(&rotation, &matrix);
            matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&velocity, &child->velocity, &flag);
            child->spin = rand() % 4096;
        }
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0xFA, effect->target, AKAO_PAN_CENTER);
    }
    if (effect->frame == MISSILE_FRAMES) {
        for (i = 0; i < IMPACT_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1000 - 500;
            child->pos.vy += rand() % 1000 - 500;
            child->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++effect->frame == 45) {
        effect->startFrame = EFFECT_DONE;
    }
}
