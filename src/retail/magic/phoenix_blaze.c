//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

extern ModelRenderDesc g_MagicBird;
extern ModelRenderDesc g_MagicBirdHead;
extern VECTOR g_MagicBirdScale;
extern SVECTOR g_MagicBirdAngles;
extern SVECTOR g_MagicBirdStep;

// In the scratchpad
typedef struct {
    MATRIX local;
    MATRIX matrix;
    MATRIX body;
    VECTOR step;
    SVECTOR rotation;
} MagicBirdWork;

#define BIRD_WORK ((MagicBirdWork*)0x1F800000)

// The head stays in its place while the body, four models one behind the other, moves on by 1000 each frame and starts
// over after its own length. Both roll slowly.
void MagicDrawBird(void) {
    MATRIX* local = &BIRD_WORK->local;
    MATRIX* matrix = &BIRD_WORK->matrix;
    MATRIX* body = &BIRD_WORK->body;
    VECTOR* step = &BIRD_WORK->step;
    SVECTOR* rotation = &BIRD_WORK->rotation;
    MagicPhoenixEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 angle;
    s32 headAngle;
    s32 i;

    frame = effect->frame;
    if (frame < 50) {
        g_MagicBirdHead.color = 0;
        g_MagicBird.color = 0;
    } else {
        frame -= 50;
        if (frame >= 15) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicBird.color = g_MagicBirdHead.color = frame * 0x1000 / 15;
    }
    RotMatrixYXZ(&g_MagicBirdAngles, body);
    body->t[0] = 0;
    body->t[1] = 0;
    body->t[2] = 0;
    CompMatrix(&g_MagicView, body, body);
    rotation->vx = 0;
    rotation->vy = 0x800;
    angle = effect->frame;
    rotation->vz = angle << 5;
    RotMatrix(rotation, local);
    local->t[0] = effect->pos.vx;
    local->t[1] = effect->pos.vy;
    local->t[2] = effect->pos.vz;
    ScaleMatrix(local, &g_MagicBirdScale);
    CompMatrix(body, local, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    ApplyRotMatrix(&g_MagicBirdStep, step);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBird, &g_cDb->ot[682], 0, g_MagicPrimBuffer);
    for (i = 1; i < 4; i++) {
        matrix->t[0] += step->vx;
        matrix->t[1] += step->vy;
        matrix->t[2] += step->vz;
        SetTransMatrix(matrix);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBird, &g_cDb->ot[682], 0, g_MagicPrimBuffer);
    }
    headAngle = effect->frame;
    rotation->vz = headAngle << 5;
    RotMatrix(rotation, local);
    local->t[0] = effect->velocity.vx;
    local->t[1] = effect->velocity.vy;
    local->t[2] = effect->velocity.vz;
    ScaleMatrix(local, &g_MagicBirdScale);
    CompMatrix(body, local, local);
    SetRotMatrix(local);
    SetTransMatrix(local);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBirdHead, &g_cDb->ot[682], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
    effect->pos.vz += 1000;
    if (effect->pos.vz >= 15000) {
        effect->pos.vz -= 9216;
    }
}
