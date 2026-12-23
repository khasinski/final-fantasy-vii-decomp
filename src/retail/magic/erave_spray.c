//! PSYQ=3.3 CC1=2.6.3
#include "erave.h"

void MagicDrawSpray(void) {
    MagicEraveEffect* effect = CURRENT_EFFECT;
    MagicSpray* sprays = g_MagicSprays[effect->u.attack.target];
    MagicSpray* spray;
    s32 angle;
    s32 speed;
    s32 size;
    s32 i;
    s32 j;
    s32 k;

    for (k = 0; k < SPRAY_LENGTH; k++) {
        if (sprays[k].active) {
            g_MagicSpraySprite.color.r = g_MagicSpraySprite.color.g = g_MagicSpraySprite.color.b =
                0x80 - (u8)sprays[k].frame * 8;
            BattleSetBillboardMatrix(&sprays[k].pos, sprays[k].size, -(sprays[k].size >> 3));
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpraySprite, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                sprays[k].pos.vx += sprays[k].velocity.vx;
                sprays[k].pos.vy += sprays[k].velocity.vy;
                sprays[k].pos.vz += sprays[k].velocity.vz;
                sprays[k].velocity.vy += sprays[k].velocity.pad;
                sprays[k].velocity.pad += sprays[k].velocity.pad >> 4;
                sprays[k].size -= 0x40;
                if (sprays[k].pos.vy > 0 || sprays[k].frame >= 15) {
                    sprays[k].active = 0;
                }
                sprays[k].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < 2) {
        size = 0x1800;
        for (i = 0; i < 12; i++) {
            for (j = 0; j < SPRAY_LENGTH; j++) {
                if (!sprays[j].active) {
                    break;
                }
            }
            if (j >= SPRAY_LENGTH) {
                break;
            }
            spray = (MagicSpray*)(j * sizeof(MagicSpray) + (s32)sprays);
            spray->active = 1;
            spray->frame = 0;
            spray->pos.vx = effect->pos.vx + rand() % 200 - 100;
            spray->pos.vy = effect->pos.vy + rand() % 200 - 100;
            spray->pos.vz = effect->pos.vz + rand() % 200 - 100;
            if (effect->u.attack.hit > 0) {
                angle = rand() % 0x1000;
                speed = rand() % 190 + 140;
                spray->velocity.vx = -((rsin(angle) * speed) >> 12);
                spray->velocity.vy = -(rand() % 270 + 120);
                spray->velocity.vz = (rcos(angle) * speed) >> 12;
                spray->velocity.pad = rand() % 20 + 16;
                angle = rand() % 0x900 + 0x600 - effect->frame * 0x200;
                spray->size = (size * angle) >> 12;
            } else {
                angle = rand() % 0x1000;
                speed = rand() % 90 + 70;
                spray->velocity.vx = -((rsin(angle) * speed) >> 12);
                spray->velocity.vy = -(rand() % 140 + 60);
                spray->velocity.vz = (rcos(angle) * speed) >> 12;
                spray->velocity.pad = rand() % 10 + 8;
                angle = rand() % 0x700 + 0x400 - effect->frame * 0x180;
                spray->size = (size * angle) >> 12;
            }
        }
    }
    effect->frame++;
}
