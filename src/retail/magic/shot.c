//! PSYQ=3.3 CC1=2.6.3

#include "shot.h"

#ifndef SHOT_FLIGHT_TIME
#define SHOT_FLIGHT_TIME SHOT_FLIGHT
#endif

extern SpriteRenderDesc g_MagicShot;
extern SpriteAnim g_MagicShotHead;
extern SpriteAnim g_MagicShotHalo;
extern SpriteAnim g_MagicShotCore;
extern SpriteAnim g_MagicShotCoreGlow;
extern SpriteAnim g_MagicShotTail0;
extern SpriteAnim g_MagicShotTail1;
extern SpriteAnim g_MagicShotTail2;
extern SpriteAnim g_MagicShotTail3;
extern SpriteAnim g_MagicShotTail4;
extern SpriteAnim g_MagicShotTail5;
extern SpriteAnim g_MagicShotTail6;
extern SpriteAnim g_MagicShotTail7;
extern SpriteAnim g_MagicShotTail8;
extern SpriteAnim g_MagicShotTail9;
extern ModelRenderDesc g_MagicHitRing;
extern SVECTOR g_MagicHitRingRotation;

// The parts of the ball lie on the line through its place and the origin, each a sixth further back.
void MagicDrawShot(void) {
    MagicShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR pos;
    s16 i;

    for (i = 0; i < 11; i++) {
        pos.vx = effect->pos.vx * (6 - i) / 6;
        pos.vy = effect->pos.vy * (6 - i) / 6;
        pos.vz = effect->pos.vz * (6 - i) / 6;
        switch (i) {
        case 0:
            g_MagicShot.frames = &g_MagicShotHead;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 1:
            g_MagicShot.frames = &g_MagicShotHalo;
            BattleSetBillboardMatrix(&pos, (s16)(((rsin(effect->frame << 10) << 11) >> 12) + 0x2000), 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            g_MagicShot.frames = &g_MagicShotCore;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            g_MagicShot.frames = &g_MagicShotCoreGlow;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 2:
            g_MagicShot.frames = &g_MagicShotTail0;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 3:
            g_MagicShot.frames = &g_MagicShotTail1;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 4:
            g_MagicShot.frames = &g_MagicShotTail2;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 5:
            g_MagicShot.frames = &g_MagicShotTail3;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 6:
            g_MagicShot.frames = &g_MagicShotTail4;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 7:
            g_MagicShot.frames = &g_MagicShotTail5;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 8:
            g_MagicShot.frames = &g_MagicShotTail6;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 9:
            g_MagicShot.frames = &g_MagicShotTail7;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 10:
            g_MagicShot.frames = &g_MagicShotTail8;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        case 11: // never reached
            g_MagicShot.frames = &g_MagicShotTail9;
            BattleSetBillboardMatrix(&pos, 0x1000, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
            break;
        }
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == SHOT_FLIGHT_TIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawHitRing(void) {
    MATRIX view;
    MATRIX rotation;
    s32 flag;
    MagicShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s16 i;

    for (i = 0; i < 3; i++) {
        view.m[0][i] = view.m[1][i] = view.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)view.t, &flag);
    view.m[0][0] = view.m[1][1] = view.m[2][2] = effect->frame * 800 + 0x1000;
    RotMatrixYXZ(&g_MagicHitRingRotation, &rotation);
    MulMatrix(&view, &rotation);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicHitRing.color = effect->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHitRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
