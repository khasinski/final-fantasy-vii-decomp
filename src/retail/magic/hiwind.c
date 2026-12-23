//! PSYQ=3.3 CC1=2.6.3
#include "hiwind.h"

extern void* g_BattlePrim;
extern s16 g_MagicFlashLevel;
extern SpriteRenderDesc g_MagicFlame;
extern VECTOR g_MagicFlameScale;
extern s32 g_MagicFlameFrameCount;
extern SpriteRenderDesc g_MagicSmoke;
extern s32 g_MagicSmokeFrameCount;
extern VECTOR g_MagicBombScale;
extern ModelRenderDesc g_MagicBomb;
extern SVECTOR g_MagicBombAngles;
extern ModelRenderDesc g_MagicBlast;
extern SVECTOR g_MagicBlastAngles;
extern VECTOR g_MagicBlastScale;
extern SVECTOR g_MagicTargetPos;

void BattleMatrixOrthonormalize(MATRIX* m);

void MagicDrawFlash(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashLevel, g_MagicFlashLevel, g_MagicFlashLevel);
    if (!g_BattlePaused) {
        g_MagicFlashLevel -= 15;
        if (++effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlame(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;

    RotMatrixYXZ(&effect->velocity, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    BattleMatrixOrthonormalize(&view);
    ScaleMatrix(&view, &g_MagicFlameScale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicFlame.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicFlameFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnFlames(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* flame;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 3; i++) {
        angle = rand() % 4096;
        flame = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
        flame->pos.vx = g_MagicTargetPos.vx;
        flame->pos.vy = g_MagicTargetPos.vy;
        flame->pos.vz = g_MagicTargetPos.vz;
        flame->pos.vx += (rsin(angle) * 1000) >> 12;
        flame->pos.vz += (rcos(angle) * 1000) >> 12;
        flame->velocity.vx = -500 - rand() % 500;
        flame->velocity.vy = angle;
        flame->velocity.vz = 0;
    }
    if (++effect->frame == FLASH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawSmoke(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= 2) {
        BattleSetBillboardMatrix(&effect->pos, 0x1C00, 0);
        g_MagicSmoke.frameIndex = effect->frame - 2;
        level = 0x20;
        if (effect->frame == 2) {
            level = 0x80;
        }
        g_MagicSmoke.color.r = g_MagicSmoke.color.g = g_MagicSmoke.color.b = level;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicSmokeFrameCount + 2) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBomb(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* child;
    MATRIX matrix;
    MATRIX direction;
    MATRIX view;

    BattleMatrixFromDirection(&effect->velocity, &direction);
    RotMatrixYXZ(&g_MagicBombAngles, &matrix);
    MulMatrix0(&direction, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicBombScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBomb, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy -= 60;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        if (++effect->frame == BOMB_FRAMES) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBlast(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;

    RotMatrix(&g_MagicBlastAngles, &matrix);
    g_MagicBlastScale.vx = g_MagicBlastScale.vz = (BLAST_FRAMES - effect->frame) * 1600;
    ScaleMatrix(&matrix, &g_MagicBlastScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
