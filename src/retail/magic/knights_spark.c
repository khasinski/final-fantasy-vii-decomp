//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define SPARK_FRAMES 8
#define LINE_G3_CODE 0x58
#define LINE_G3_ADD_CODE 0x5A // semi-transparent

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KnightModelSpark;

typedef struct {
    MATRIX m;
    s32 otz;
    s32 depth;
    s32 flag;
} KnightModelSparkWork;

extern KnightModelSpark g_BattleEffectSlots[];
extern SVECTOR g_MagicSparkLine[3];
extern KnightModelSparkWork* g_MagicSparkWork;

// A bent white line that spins around a knight while he fades in or out.
void MagicDrawKnightSpark(void) {
    KnightModelSpark* spark = CURRENT_EFFECT;
    s32 bend = (rsin((spark->frame << 12) / SPARK_FRAMES) * 100) >> 12;
    LINE_G3* line = g_BattlePrim;

    g_MagicSparkLine[0].vy = -(g_MagicSparkLine[2].vy = bend);
    RotMatrixYXZ(&spark->rot, &g_MagicSparkWork->m);
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&spark->pos, (VECTOR*)g_MagicSparkWork->m.t, &g_MagicSparkWork->flag);
    SetRotMatrix(&g_MagicSparkWork->m);
    SetTransMatrix(&g_MagicSparkWork->m);
    g_MagicSparkWork->otz = RotTransPers3(
        &g_MagicSparkLine[0], &g_MagicSparkLine[1], &g_MagicSparkLine[2], (s32*)&line->x0, (s32*)&line->x1,
        (s32*)&line->x2, &g_MagicSparkWork->depth, &g_MagicSparkWork->flag);
    if (!(g_MagicSparkWork->flag & GTE_CLIP_FLAGS)) {
        setlen(line, 7);
        setcode(line, LINE_G3_CODE);
        line->pad = 0x55555555;
        *(u32*)&line->r0 = LINE_G3_ADD_CODE << 24;
        *(u32*)&line->r1 = 0x808080;
        *(u32*)&line->r2 = 0;

        addPrim(&g_cDb->ot[g_MagicSparkWork->otz >> 2], line);
        g_BattlePrim = line + 1;
    }
    if (!g_BattlePaused) {
        if (++spark->frame >= SPARK_FRAMES) {
            spark->startFrame = EFFECT_DONE;
        } else {
            spark->rot.vz += rand() % 0x400 + 0x200;
        }
    }
}
