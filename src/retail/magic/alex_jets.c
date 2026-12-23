//! PSYQ=3.3 CC1=2.6.3
#include "alex_beam.h"

#define JET_COUNT 3

typedef struct {
    SVECTOR vec;
    MATRIX rot;
} AlexJetWork;

extern SVECTOR g_BattleCameraPos;
extern SpriteAnim g_MagicSmokeAnim;
extern s16 g_MagicJetAngles[JET_COUNT];
extern s16 g_MagicJetFrames[JET_COUNT];
extern s16 g_MagicJetSpeeds[JET_COUNT];
extern SVECTOR g_MagicMouthPos;
extern AlexJetWork* g_MagicJetWork;

// Shakes the camera up and down, less and less.
void MagicShakeCamera(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 offset;

    if (!g_BattlePaused) {
        offset = (effect->frame << 12) / 10;
        offset = ((0x1000 - offset) * 40) >> 12;
        if (effect->frame & 1) {
            g_BattleCameraPos.vy += offset;
            g_BattleCameraTarget.vy += offset;
        } else {
            g_BattleCameraPos.vy -= offset;
            g_BattleCameraTarget.vy -= offset;
        }
        effect->frame++;
        if (effect->frame >= 10) {
            effect->state = EFFECT_DONE;
        }
    }
}

void MagicUpdateDampedSmoke(void) {
    AlexEffect* effect = CURRENT_EFFECT;

    MagicDrawAlexSmoke(&effect->pos, effect->frame, effect->scale);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            effect->state = EFFECT_DONE;
        } else {
            effect->pos.vx += effect->vel.vx;
            effect->pos.vy += effect->vel.vy;
            effect->pos.vz += effect->vel.vz;
            effect->vel.vx = (effect->vel.vx * 15) >> 4;
            effect->vel.vz = (effect->vel.vz * 15) >> 4;
        }
    }
}

void MagicUpdateSubSmokeDamped(AlexSubSlot* slot) {
    MagicSetBillboardAt(&slot->pos, slot->scale, 0);
    g_MagicSmokeDesc2.frame = ((slot->frame * (u8)g_MagicSmokeAnim.frameCount) / 10) | 0x8000;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDesc2, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 10) {
            slot->state = -1;
        } else {
            slot->pos.vx += slot->vel.vx;
            slot->pos.vy += slot->vel.vy;
            slot->pos.vz += slot->vel.vz;
            slot->vel.vx = (slot->vel.vx * 7) >> 3;
            slot->vel.vy = (slot->vel.vy * 7) >> 3;
            slot->vel.vz = (slot->vel.vz * 7) >> 3;
        }
    }
}

// Blows smoke out of the mouth in jets that keep their direction for a few frames.
// Declared with a result that it never sets.
s32 MagicSpawnMouthSmoke(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    AlexSubSlot* smoke;
    s32 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            for (i = 0; i < JET_COUNT; i++) {
                g_MagicJetFrames[i] = 0;
            }
        }
        for (i = 0; i < JET_COUNT; i++) {
            if (--g_MagicJetFrames[i] == -1) {
                g_MagicJetAngles[i] = rand() % 0x600 + 0x100;
                g_MagicJetFrames[i] = rand() % 3 + 2;
                g_MagicJetSpeeds[i] = rand() % 300 + 100;
            }
            g_MagicJetWork->vec.vx = 0;
            g_MagicJetWork->vec.vy = g_MagicJetAngles[i];
            g_MagicJetWork->vec.vz = -0x120;
            RotMatrixYXZ(&g_MagicJetWork->vec, &g_MagicJetWork->rot);
            smoke = MagicSubAlloc200((void (*)(void*))MagicUpdateSubSmokeDamped);
            g_MagicJetWork->vec.vx = -300;
            g_MagicJetWork->vec.vy = 0;
            g_MagicJetWork->vec.vz = 0;
            ApplyMatrixSV(&g_MagicJetWork->rot, &g_MagicJetWork->vec, &g_MagicJetWork->vec);
            smoke->pos.vx = g_MagicJetWork->vec.vx + g_MagicMouthPos.vx;
            smoke->pos.vy = g_MagicJetWork->vec.vy + g_MagicMouthPos.vy;
            smoke->pos.vz = g_MagicJetWork->vec.vz + g_MagicMouthPos.vz;
            g_MagicJetWork->vec.vx = -g_MagicJetSpeeds[i];
            g_MagicJetWork->vec.vy = 0;
            g_MagicJetWork->vec.vz = 0;
            ApplyMatrixSV(&g_MagicJetWork->rot, &g_MagicJetWork->vec, &smoke->vel);
            smoke->scale = rand() % 0x800 + 0x1000;
        }
        if (++effect->frame >= 5) {
            effect->state = EFFECT_DONE;
        }
    }
}
