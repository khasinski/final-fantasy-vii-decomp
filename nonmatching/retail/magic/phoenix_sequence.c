//! PSYQ=3.3 CC1=2.6.3
// phoenix 0x41c0: 8 bytes too long. The original reads the event position through a register; here cse replaces it with
// the constant address. Inline functions, a switch, loops and separate pointers around the spawns do not change that.
// The event block is right when the label before `if (frame == 19)` has two users, as with
// `if (frame >= 0 && frame < 1)` for the pillar; then only the two instructions of the extra test are too many. So the
// original probably has a condition in or around the pillar block that disappears after the second cse pass.
#include "phoenix.h"
#include "phoenix_work.h"

#define SPARKS 100

typedef struct {
    s16 pad[2];
    SVECTOR pos;
    s16 padC[2];
    s16 direction;
} MagicSummonEvent;

extern SVECTOR g_BattleCameraPos;
extern u8 g_BattleStageHideFlags;
extern MATRIX g_MagicLocal;
extern SVECTOR g_MagicAngles;
extern s16 g_MagicScreen[2];
extern RECT g_MagicScreenArea;
extern SVECTOR g_MagicSeat[2];
extern MagicWork* g_MagicWork;
extern s32 g_MagicTargets;

void MagicOpenSky(s16* screen, RECT* area);
void MagicBuildSky(void);
void MagicDrawSky(void);
void MagicDrawFlame(void);
void MagicDrawPillar(void);
void MagicAddEmbers(void);
void MagicAddFeathers(void);
void MagicSinkModel(void);
void MagicDrawHalo(void);
void MagicDrawBurst(void);
void MagicDrawGlow(void);
void MagicAddRays(void);
void MagicDrawBird(void);
void MagicAddWaves(void);

// Not matching: the original reads the place of the event through the register that holds &g_MagicLocal.
// Here the compiler puts the constant address back. It does not if a label stands before that block.
void MagicUpdateSequence(void) {
    MATRIX* local = &g_MagicLocal;
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* added;
    MagicSummonEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, local, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 10) {
            if (frame == 0) {
                g_MagicScreen[1] = ReadGeomScreen() * 24;
                MagicOpenSky(g_MagicScreen, &g_MagicScreenArea);
                MagicBuildSky();
            }
        } else if ((frame -= 10) < 45) {
            if (frame == 0) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
                added->pos.vx = 0;
                added->pos.vy = -3125;
                added->pos.vz = 0;
                added->velocity.vx = 0;
                added->velocity.vy = 156;
                added->velocity.vz = 0;
                added->scale = 0x1000;
                BattleEffectRegister(MagicDrawSky);
                BattleAkaoCommand(0x22, 0x40, 0x1F1, 0x1F2, 0x1F3);
            }
        } else if ((frame -= 45) < 20) {
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x1F4, 0x1F5, 0x1F6);
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
                added->pos.vx = 0;
                added->pos.vy = 0;
                added->pos.vz = 0;
            }
            if (frame == 19) {
                event = (MagicSummonEvent*)BattleEventQueuePush(1);
                event->pos.vx = local->t[0];
                event->pos.vy = -1000;
                event->pos.vz = local->t[2];
                event->direction = g_MagicAngles.vy ^ 0x800;
            }
        } else if ((frame -= 20) < 20) {
            if (frame == 0) {
                BattleEffectRegister(MagicAddEmbers);
                BattleEffectRegister(MagicAddFeathers);
                BattleEffectRegister(MagicSinkModel);
                BattleEffectRegister(MagicDrawHalo);
            }
        } else if ((frame -= 20) < 25) {
            if (frame < 15) {
                // The camera rides on the bird.
                BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleModels[3].boneTransforms[0].m, &g_MagicWork->matrix);
                SetRotMatrix(local);
                SetTransMatrix(&g_MagicWork->matrix);
                RotTrans(&g_MagicSeat[0], &g_MagicWork->world, (long*)&g_MagicWork->flag);
                g_BattleCameraTarget.vx = g_MagicWork->world.vx;
                g_BattleCameraTarget.vy = g_MagicWork->world.vy;
                g_BattleCameraTarget.vz = g_MagicWork->world.vz;
                RotTrans(&g_MagicSeat[1], &g_MagicWork->world, (long*)&g_MagicWork->flag);
                g_BattleCameraPos.vx = g_MagicWork->world.vx;
                g_BattleCameraPos.vy = g_MagicWork->world.vy;
                g_BattleCameraPos.vz = g_MagicWork->world.vz;
            }
        } else if ((frame -= 25) < 10) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawBurst);
                for (i = 0; i < SPARKS; i++) {
                    g_MagicBurst[i].pos.vx = 0;
                    g_MagicBurst[i].pos.vy = -2000;
                    g_MagicBurst[i].pos.vz = 0;
                    g_MagicBurst[i].scale = rand() % 1024 + 512;
                    g_MagicWork->point.vx = rand() & 0x1FF;
                    g_MagicWork->point.vy = 0;
                    g_MagicWork->point.vz = rand() % 4096;
                    RotMatrixYXZ(&g_MagicWork->point, &g_MagicWork->matrix);
                    g_MagicWork->point.vx = 0;
                    g_MagicWork->point.vy = -(rand() % 200 + 300);
                    g_MagicWork->point.vz = 0;
                    ApplyMatrixSV(&g_MagicWork->matrix, &g_MagicWork->point, &g_MagicBurst[i].velocity);
                }
            }
        } else if ((frame -= 10) < 20) {
            if (frame == 0) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
                added->pos.vx = 0;
                added->pos.vy = -3000;
                added->pos.vz = 0;
            }
        } else if ((frame -= 20) < 20) {
            if (frame == 0) {
                BattleAkaoCommand(0x22, 0x40, 0x1F7, 0x1F8, 0x1F9);
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicAddRays)];
                added->pos.vx = 0;
                added->pos.vy = -3000;
                added->pos.vz = -1000;
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBird)];
                added->pos.vx = 0;
                added->pos.vy = -3000;
                added->pos.vz = 14000;
                added->velocity.vx = 0;
                added->velocity.vy = -3000;
                added->velocity.vz = -7000;
                BattleEffectRegister(MagicAddWaves);
            }
        } else if ((frame -= 20) < 45) {
            if (frame == 43) {
                BattleEventQueuePush(2);
            }
        } else {
            for (i = 0; i < 10; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
