//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

// Clouds of dust that start on a circle and fly outwards. The unit that includes this one for the
// dust under the falling pieces sets its own numbers.
#ifndef PUFF_UPDATE
#define PUFF_UPDATE MagicUpdatePuffs
#define PUFF_SPRITE g_MagicMistSprite
#define PUFF_MATRIX g_MagicMistMat
#define PUFF_GROWTH 16
#define PUFF_END 72       // of the effect, in frames
#define PUFF_SPAWN_END 54 // no new ones after that
#define PUFF_MAX 24       // new ones in one frame
#define PUFF_RADIUS (rand() % 240 + g_MagicFogRadius)
#define PUFF_HEIGHT 40
#define PUFF_SPEED (rand() % 95 + 190)
#define PUFF_SCALE (rand() % 0xD00 + 0x600)
#endif

#define PUFF_COUNT 300
#define PUFF_LIFETIME 15

typedef struct {
    s16 state;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 pad0A[2];
    s16 speed;
    s16 pad10;
    s16 speedStep;
    s16 pad14[2];
    s16 spawnCount;
    s16 pad1A;
    s16 pool;
    s16 pad1E;
} HadesPuffEffect;

extern HadesPuffEffect g_BattleEffectSlots[];
extern SpriteRenderDesc PUFF_SPRITE;
extern MATRIX PUFF_MATRIX;
extern s32 g_MagicFogRadius;

void PUFF_UPDATE(void) {
    MATRIX mat;
    HadesPuffEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesMistParticle* pool = &g_MagicParticles->u.mist[slot->pool * PUFF_COUNT];
    HadesMistParticle* puff;
    s32 i;
    s32 n;
    s32 angle;
    s32 radius;
    s32 speed;
    s32 size;

    for (i = 0; i < PUFF_COUNT; i++) {
        puff = &pool[i];
        if (puff->active) {
            PUFF_SPRITE.frameIndex = puff->frame | 0x8000;
            PUFF_SPRITE.clutBias = 0x40;
            PUFF_MATRIX.m[0][0] = PUFF_MATRIX.m[1][1] = PUFF_MATRIX.m[2][2] = puff->scale;
            PUFF_MATRIX.t[0] = puff->x;
            PUFF_MATRIX.t[1] = puff->y;
            PUFF_MATRIX.t[2] = puff->z;
            CompMatrix(&g_MagicWorldMat, &PUFF_MATRIX, &mat);
            SetRotMatrix(&PUFF_MATRIX);
            SetTransMatrix(&mat);
            g_BattlePrim = BattleSpriteAnimAdd(&PUFF_SPRITE, g_cDb->ot, 12, g_BattlePrim);
            if (!g_BattlePaused) {
                puff->x += puff->vx;
                puff->z += puff->vz;
                puff->vx -= puff->vx >> 3;
                puff->vz -= puff->vz >> 3;
                puff->scale += PUFF_GROWTH;
                if (puff->frame >= PUFF_LIFETIME) {
                    puff->active = 0;
                }
                puff->frame++;
            }
        }
    }
    if (!g_BattlePaused) {
        if (slot->frame >= PUFF_END) {
            slot->state = -1;
        }
        if (slot->frame < PUFF_SPAWN_END) {
            size = 0x1900;
            if (slot->spawnCount > PUFF_MAX) {
                slot->spawnCount = PUFF_MAX;
            }
            slot->spawnCount++;
            for (i = 0; i < slot->spawnCount; i++) {
                for (n = 0; n < PUFF_COUNT; n++) {
                    if (!pool[n].active) {
                        break;
                    }
                }
                if (n >= PUFF_COUNT) {
                    break;
                }
                pool[n].active = 1;
                pool[n].frame = 0;
                angle = rand() % 0x1000;
                radius = PUFF_RADIUS;
                pool[n].x = slot->x + (rcos(angle) * radius >> 12);
                pool[n].y = slot->y - rand() % PUFF_HEIGHT;
                pool[n].z = slot->z - (rsin(angle) * radius >> 12);
                speed = PUFF_SPEED;
                radius = slot->speed + speed;
                pool[n].vx = rcos(angle) * radius >> 12;
                pool[n].vz = -(rsin(angle) * radius >> 12);
                angle = PUFF_SCALE;
                pool[n].scale = size * angle >> 12;
            }
            slot->speed += slot->speedStep;
            if (slot->speed < 0) {
                slot->speed = 0;
            }
        }
        slot->frame++;
    }
}
