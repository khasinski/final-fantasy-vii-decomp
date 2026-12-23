//! PSYQ=3.6 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

#define SWIRL_VERTICES 341
#define SWIRL_SHAPES 8
#define SHAPE_FRAMES 4
#define SWIRL_DISTANCE 1000
#define MIRRORED 1

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 padE[9];
} MagicStingEffect;

typedef struct {
    s32 size;
    SVECTOR vertices[SWIRL_VERTICES];
} MagicSwirlModel;

extern MagicStingEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
extern SpriteRenderDesc g_MagicDust;
extern SpriteAnim g_MagicDustFrames;
extern MATRIX g_MagicPictureView;
extern MATRIX g_MagicPicturePlace;
extern RECT g_MagicPictureRect;
extern s32 g_MagicSwirlDust; // every 256 make a cloud
extern s32 g_MagicSwirlSide;
extern SVECTOR g_MagicSwirlDustAngles;
extern VECTOR g_MagicSwirlDustScale;
extern ModelRenderDesc g_MagicSwirl;
extern SVECTOR* g_MagicSwirlShapes[SWIRL_SHAPES - 1];
extern SVECTOR g_MagicSwirlAngles;
extern VECTOR g_MagicSwirlScale;
extern MagicSwirlModel g_MagicSwirlModel;
extern SVECTOR g_MagicSwirlDeltas[SWIRL_VERTICES];

void MagicSetSpriteMatrix(SVECTOR* pos, s16 scale, s32 depth);
void MagicRenderStageToRect(MATRIX* matrix, RECT* screen);
void MagicStartShape(MagicSwirlModel* model, SVECTOR* shape, SVECTOR* deltas);
void MagicBlendShape(MagicSwirlModel* model, SVECTOR* shape, SVECTOR* deltas, s32 amount);
void* MagicAddMirroredPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);

void MagicAddDustSprite(SVECTOR* pos, s32 frame, s16 scale) {
    MagicSetSpriteMatrix(pos, scale, -1000);
    g_MagicDust.frameIndex = frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_BattlePrim);
}

void MagicDrawDust(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;

    MagicAddDustSprite(&effect->pos, effect->frame, effect->scale);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicDustFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawPicture(void) {
    MATRIX matrix;

    CompMatrix(&g_MagicPictureView, &g_MagicPicturePlace, &matrix);
    MagicRenderStageToRect(&matrix, &g_MagicPictureRect);
}

// Where the swirl still moves up it takes dust along, on both sides in turn.
void MagicAddSwirlDust(void) {
    SVECTOR* vertices = g_MagicSwirlModel.vertices;
    MATRIX matrix;
    VECTOR pos;
    long flag;
    MagicStingEffect* dust;
    s32 first;
    s32 vertex;
    s32 i;

    RotMatrix(&g_MagicSwirlDustAngles, &matrix);
    ScaleMatrix(&matrix, &g_MagicSwirlDustScale);
    matrix.t[0] = SWIRL_DISTANCE;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicSwirlDust += 768;
    while (g_MagicSwirlDust >= 256) {
        first = rand() % SWIRL_VERTICES;
        for (i = 0; i < SWIRL_VERTICES; i++) {
            vertex = first + i;
            vertex %= SWIRL_VERTICES;
            if (g_MagicSwirlDeltas[vertex].vy > 0) {
                dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
                RotTrans(&vertices[vertex], &pos, &flag);
                dust->pos.vx = pos.vx;
                dust->pos.vy = pos.vy;
                dust->pos.vz = pos.vz;
                if (g_MagicSwirlSide != 0) {
                    dust->pos.vx = -dust->pos.vx;
                }
                g_MagicSwirlSide ^= 1;
                dust->scale = rand() % 2048 + 6144;
                break;
            }
        }
        g_MagicSwirlDust -= 256;
    }
}

// Two of them, one the mirror image of the other.
void MagicDrawSwirl(void) {
    MagicStingEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    s32 frame;
    s32 amount;
    s32 step;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < (SWIRL_SHAPES - 1) * SHAPE_FRAMES) {
            amount = frame * 0x1000 / ((SWIRL_SHAPES - 1) * SHAPE_FRAMES);
            step = frame % SHAPE_FRAMES;
            if (step == 0) {
                MagicStartShape(&g_MagicSwirlModel, g_MagicSwirlShapes[frame / SHAPE_FRAMES], g_MagicSwirlDeltas);
            }
            MagicBlendShape(&g_MagicSwirlModel, g_MagicSwirlShapes[frame / SHAPE_FRAMES], g_MagicSwirlDeltas,
                            ((step + 1) << 12) / SHAPE_FRAMES);
            g_MagicSwirl.color = 0x1000 - amount;
            MagicAddSwirlDust();
        } else if ((frame -= (SWIRL_SHAPES - 1) * SHAPE_FRAMES) < 45) {
            g_MagicSwirl.color = 0;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->frame++;
    }
    SetFarColor(0x80, 0x80, 0x80);
    g_MagicSwirlAngles.vy = 0x80;
    RotMatrixYXZ(&g_MagicSwirlAngles, &matrix);
    ScaleMatrix(&matrix, &g_MagicSwirlScale);
    matrix.t[0] = -SWIRL_DISTANCE;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    CompMatrix(&g_MagicView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicSwirl.flags |= MIRRORED;
    g_BattlePrim = BattleModelAddPrims(&g_MagicSwirl, g_cDb->ot, 12, g_BattlePrim);
    g_MagicSwirlAngles.vy = -0x80;
    RotMatrixYXZ(&g_MagicSwirlAngles, &matrix);
    ScaleMatrix(&matrix, &g_MagicSwirlScale);
    matrix.t[0] = SWIRL_DISTANCE;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    CompMatrix(&g_MagicView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicSwirl.flags &= ~MIRRORED;
    g_BattlePrim = MagicAddMirroredPrims(&g_MagicSwirl, g_cDb->ot, 12, g_BattlePrim);
}
