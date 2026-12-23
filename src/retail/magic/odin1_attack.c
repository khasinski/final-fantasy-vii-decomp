//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
typedef struct {
    s16 pad0[6];
    void* buffer;
    s16 file;
} LoadFileEvent;

#define ODIN_IMPACT_FILE 2

extern MATRIX g_MagicView;
extern MATRIX g_MagicStageMatrix;
extern s16 g_BattleProjection;
extern u8 g_BattleStageHideFlags;
extern s32 g_MagicVictim;
extern u8 g_MagicTim[];
extern s32 g_MagicMorphLevel;
extern s32 g_MagicBladeTilt;
extern s32 g_MagicBeamAngle;
extern SVECTOR g_MagicSparkPos[4];
extern s16 g_MagicSparkScales[4];

void MagicSpawnShake(s32 strength, s32 rise, s32 hold, s32 fall);
void MagicStartZoom(s32 from, s32 to, s32 frames);
void MagicDrawSky(void);
void MagicUpdateRain(void);
void MagicDrawLightning(void);
void MagicUpdateSwirl(void);
void MagicUpdateRider(void);
void MagicDrawSpear(void);
void MagicUpdateMist(void);
void MagicSpawnDust(void);
void MagicUpdateMorph(void);
void MagicDrawBlade(void);
void MagicUpdateFade(void);
void MagicDrawRay(void);
void MagicDrawSpark(void);
void MagicDrawPillar(void);
void MagicDrawGlare(void);
void MagicDrawSplash(void);

// The whole attack, one act after another.
void MagicUpdateAttack(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicOdinEffect* child;
    LoadFileEvent* event;
    s32 frame;
    s32 i;
    s32 angle;
    s32 distance;

    CompMatrix(&g_BattleWorldView.m, &g_MagicStageMatrix, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 5) {
        goto next;
    }
    frame -= 5;
    if (frame < 65) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawSky);
            BattleEffectRegister(MagicUpdateRain);
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLightning)];
            child->startFrame = 0;
        }
        if (frame == 15) {
            BattleEffectRegister(MagicUpdateSwirl);
            BattleFixedPointRampUpdateInit(0xFF0, 110);
            g_BattleStageFarColor.r = 16;
            g_BattleStageFarColor.g = 16;
            g_BattleStageFarColor.b = 0;
        }
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x253, 0x254, 0x255);
        }
        goto next;
    }
    frame -= 65;
    if (frame < 15) {
        goto next;
    }
    frame -= 15;
    if (frame < 15) {
        if (frame == 14) {
            BattleEffectRegister(MagicUpdateRider);
        }
        goto next;
    }
    frame -= 15;
    if (frame < 15) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawSpear);
            BattleEffectRegister(MagicUpdateMist);
        }
        goto next;
    }
    frame -= 15;
    if (frame < 15) {
        goto next;
    }
    frame -= 15;
    if (frame < 60) {
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnDust);
            BattleAkaoCommand(0x21, 0x40, 0x256, 0x257);
        }
        goto next;
    }
    frame -= 60;
    if (frame < 15) {
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x258, 0x259, 0x25A);
        }
        goto next;
    }
    frame -= 15;
    if (frame < 25) {
        goto next;
    }
    frame -= 25;
    if (frame < 20) {
        goto next;
    }
    frame -= 20;
    if (frame < 12) {
        if (frame == 11) {
            MagicStartZoom(0x80, 0x80, 18);
        }
        goto next;
    }
    frame -= 12;
    if (frame < 18) {
        if (frame == 0) {
            event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
            event->file = ODIN_IMPACT_FILE;
            event->buffer = g_MagicTim;
        }
        if (frame == 17) {
            BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
            g_BattleProjection = 0x200;
        }
        goto next;
    }
    frame -= 18;
    if (frame < 20) {
        if (frame == 0) {
            BattleEffectRegister(MagicUpdateMorph);
            g_MagicMorphLevel = 0;
        }
        goto next;
    }
    frame -= 20;
    if (frame < 15) {
        g_MagicMorphLevel = (frame << 12) / 15;
        g_MagicMorphLevel = rsin(rsin(rsin(rsin(g_MagicMorphLevel / 4) / 4) / 4) / 4);
        g_MagicBladeTilt = ((g_MagicMorphLevel * -0x100) >> 12) + 0x400;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlade)];
        child->startFrame = frame;
        child->pos.vx = 0;
        child->pos.vy = -22000;
        child->pos.vz = 0;
        child->rotation.vx = 0;
        child->rotation.vy = g_MagicBeamAngle += (rand() & 0x7FF) + 0x400;
        child->rotation.vz = 0x380;
        child->scale = 0x1000;
        child->width = rand() % 200 + 100;
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x25B, 0x25C, 0x25D);
        }
        goto next;
    }
    frame -= 15;
    if (frame < 25) {
        if (frame == 0) {
            BattleEffectRegister(MagicUpdateFade);
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
        child->startFrame = frame;
        child->pos.vx = 0;
        child->pos.vy = -9000;
        child->pos.vz = 3400;
        child->rotation.vx = 0;
        child->rotation.vy = g_MagicBeamAngle += (rand() & 0x7FF) + 0x400;
        child->rotation.vz = (rand() & 0x7F) + 640;
        child->scale = 0x4000;
        child->width = rand() % 200 + 100;
        if (frame == 24) {
            MagicStartZoom(0x100, 0x100, 15);
        }
        goto next;
    }
    frame -= 25;
    if (frame < 15) {
        if (frame == 14) {
            g_BattleProjection = 0x200;
        }
        goto next;
    }
    frame -= 15;
    if (frame < 10) {
        if (frame == 0) {
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                child->pos = g_MagicSparkPos[i];
                child->rotation.vx = 0;
                child->rotation.vy = rand() & 0xFFF;
                child->rotation.vz = 0;
                child->scale = g_MagicSparkScales[i];
            }
        }
        goto next;
    }
    frame -= 10;
    if (frame < 30) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawPillar);
            g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlare)].pos = effect->pos;
            for (i = 0; i < 20; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
                child->pos.vx = 0;
                child->pos.vy = 0;
                child->pos.vz = 3400;
                angle = (i << 12) / 20 + rand() % 204;
                distance = rand() % 200 + 200;
                child->rotation.vx = (rsin(angle) * distance) >> 12;
                child->rotation.vy = 0;
                child->rotation.vz = (rcos(angle) * distance) >> 12;
                child->scale = 0x4000;
            }
            MagicSpawnShake(200, 0, 0, 10);
            BattleQueueTargetImpact(g_MagicVictim);
        }
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x25E, 0x25F, 0x260);
        }
        goto next;
    }
    g_BattleStageHideFlags = 0;
    effect->startFrame = EFFECT_DONE;
next:
    effect->frame++;
}
