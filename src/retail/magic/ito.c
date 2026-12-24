//! PSYQ=3.3 CC1=2.6.3
#include "ito.h"

#define SPIT_FRAMES 10
#define LINES_FADE 32 // the frame in which the lines begin to fade

extern s32 g_MagicSpitFrameCount;
extern SpriteRenderDesc g_MagicSpit;
extern SpriteRenderDesc g_MagicWeb;
extern SpriteAnim* g_MagicWebFrames[2];

void MagicDrawSpit(void) {
    MagicThreadEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x3000, 0);
    g_MagicSpit.frameIndex = effect->frame % g_MagicSpitFrameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == SPIT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawWeb(void) {
    MagicThreadEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicWeb.frameIndex = effect->frame;
    g_MagicWeb.frames = g_MagicWebFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicWeb, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicWebFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

MagicThreadLine* MagicAddLine(void) {
    s16 i;

    for (i = 0; i < LINE_COUNT; i++) {
        if (g_MagicLines[i].used == 0) {
            g_MagicLines[i].used = 1;
            g_MagicLines[i].frame = 0;
            return &g_MagicLines[i];
        }
    }
    return NULL;
}

void MagicDrawLines(u32 level) {
    long p;
    long flag;
    LINE_F2* line;
    s32 otz;
    s16 i;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    for (i = 0; i < LINE_COUNT; i++) {
        if (g_MagicLines[i].used != 0) {
            line = g_MagicPrimBuffer;
            SetLineF2(line);
            line->code = 0x42; // LINE_F2, semi-transparent
            RotTransPers(&g_MagicLines[i].from, (long*)&line->x0, &p, &flag);
            otz = RotTransPers(&g_MagicLines[i].to, (long*)&line->x1, &p, &flag);
            if (otz > 0) {
                line->r0 = line->g0 = line->b0 = level >> 1;
                AddPrim(&g_cDb->ot[otz >> 2], line);
                g_MagicPrimBuffer = line + 1;
            }
        }
    }
}

void MagicUpdateLines(void) {
    MagicThreadEffect* effect = CURRENT_EFFECT;
    s16 frame = effect->frame;
    s16 level;
    s16 i;

    if (frame >= LINES_FADE) {
        level = (THREAD_FRAMES - frame) << 4;
    } else {
        level = 0x80;
    }
    MagicDrawLines(level);
    if (!g_BattlePaused) {
        for (i = 0; i < LINE_COUNT; i++) {
            if (g_MagicLines[i].used != 0) {
                if (++g_MagicLines[i].frame == LINE_FRAMES) {
                    g_MagicLines[i].used = 0;
                }
            }
        }
        if (++effect->frame == THREAD_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
