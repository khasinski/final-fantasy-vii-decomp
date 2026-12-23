//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR center;
    s16 pad0C[10];
} HadesSequenceEffect;

extern HadesSequenceEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];
extern s16 g_MagicCameraScript[];

#define CLUT_ROW(row) ((u16*)g_MagicTexture + 10 + (row) * 16)
#define SMOKE_CLUT 4

void MagicFadeStageOut(void);
void MagicFadeStageIn(void);
void MagicSpawnFires(void);
void MagicSpawnWaves(void);
void MagicSpawnMist(void);
void MagicSpawnPillars(void);
void MagicSpawnPot(void);
void MagicSpawnRibbons(void);
void MagicSpawnLightRing(void);
void MagicSpawnModel(void);
void MagicSpawnBursts(void);
void MagicStartBlast(void);
void MagicStartStageSparks(void);
void MagicStartHits(void);
void MagicQueueImpacts(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

// The course of the summon: starts every part at its time.
void MagicUpdateSequence(void) {
    HadesSequenceEffect* slot;
    s32 frame;

    CompMatrix(&g_BattleWorldView.m, &g_MagicStageMat, &g_MagicWorldMat);
    CompMatrix(&g_MagicWorldMat, &g_MagicCauldronMat, &g_MagicCauldronWorldMat);
    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        frame = slot->frame;
        if (frame < 5) {
            if (frame == 0) {
                BattleEffectRegister(MagicFadeStageOut);
            }
        } else if ((frame -= 5) < 40) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnFires);
                BattleEffectRegister(MagicSpawnWaves);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x294, 0x295, 0x296);
            }
        } else if ((frame -= 40) < 10) {
        } else if ((frame -= 10) < 60) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnMist);
            }
        } else if ((frame -= 60) < 60) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnPillars);
            }
        } else if ((frame -= 60) < 30) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnPot);
            }
            if (frame == 3) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x297, 0x298, 0x299);
            }
        } else if ((frame -= 30) < 30) {
            if (frame == 0) {
                g_MagicRibbonCount = 0;
                BattleEffectRegister(MagicSpawnRibbons);
                BattleEffectRegister(MagicSpawnLightRing);
                BattleEffectRegister(MagicSpawnModel);
            }
        } else if ((frame -= 30) < 48) {
            if (frame == 41) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x29A, 0x29B, 0x29C);
            }
        } else if ((frame -= 48) < 62) {
        } else if ((frame -= 62) < 30) {
            if (frame == 0) {
                BattleEffectRegister(MagicSpawnBursts);
                BattleEffectRegister(MagicStartBlast);
            }
            if (frame == 3) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x29D, 0x29E, 0x29F);
            }
        } else if ((frame -= 30) < 999) {
            if (frame == 0) {
                BattleEffectRegister(MagicStartStageSparks);
                BattleEffectRegister(MagicStartHits);
                BattleEffectRegister(MagicQueueImpacts);
            }
            if (frame == 68) {
                BattleEffectRegister(MagicFadeStageIn);
                slot->state = EFFECT_DONE;
            }
        }
        slot->frame++;
    }
}

// Places the scene opposite the targets and prepares the palettes that make the smoke boil.
void MagicInitScene(void) {
    VECTOR scale;
    SVECTOR rot;
    HadesSequenceEffect* slot;
    s32 i;
    s32 j;
    u16* clut;
    u16 color;

    slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    slot->state = EFFECT_DONE;
    slot = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSequence)];
    BattleEntityGetCenter(g_MagicTargets, &slot->center);
    RotMatrixYXZ(&g_MagicStageRot, &g_MagicCauldronMat);
    scale.vx = scale.vy = scale.vz = 0xE00;
    ScaleMatrix(&g_MagicCauldronMat, &scale);
    g_MagicCauldronMat.t[0] = 0;
    g_MagicCauldronMat.t[1] = -1665;
    g_MagicCauldronMat.t[2] = 0;
    if (slot->center.vz < g_BattleModels[g_MagicCaster].rootTrans.vz) {
        g_MagicStageMat.t[2] = slot->center.vz + 5500;
    } else {
        g_MagicStageRot.vy = 0x800;
        g_MagicStageMat.t[2] = slot->center.vz - 5500;
    }
    RotMatrixYXZ(&g_MagicStageRot, &g_MagicStageMat);
    rot.vx = 0;
    rot.vy = 100;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &g_MagicFogMat);
    clut = &CLUT_ROW(SMOKE_CLUT)[1];
    for (i = 0; i < 15; i++) {
        color = *clut++;
        g_MagicPalettes[i][0] = 0;
        for (j = 0; j < 15; j++) {
            g_MagicPalettes[j][(j + i) % 15 + 1] = color;
        }
    }
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicStageMat, g_MagicCaster);
}

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicInitScene);
    g_MagicParticles = (HadesParticles*)g_MagicTexture;
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    g_MagicFinished = 0;
}
