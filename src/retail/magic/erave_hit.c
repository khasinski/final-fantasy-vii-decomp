//! PSYQ=3.3 CC1=2.6.3
#include "erave.h"

void MagicDrawSpray(void);
void MagicDrawRay(void);
void MagicDrawRing(void);
void MagicDrawRock(void);

// Each hit in the row is stronger than the one before.
void MagicUpdateHit(void) {
    MagicEraveEffect* effect = CURRENT_EFFECT;
    MagicEraveEffect* spray;
    MagicEraveEffect* ray;
    MagicEraveEffect* ring;
    MagicEraveEffect* rock;
    s32 size;
    s32 scale;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        spray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpray)];
        spray->pos = effect->pos;
        spray->u.attack.target = effect->u.attack.target;
        if (effect->u.attack.target == 0) {
            spray->u.attack.hit = -1;
        } else {
            spray->u.attack.hit = effect->u.attack.hit;
        }
    }
    if (effect->u.attack.hit < 0) {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (effect->frame == 1 && effect->u.attack.target >= 2) {
        for (i = 0; i < 12; i++) {
            ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ring->pos = effect->pos;
            ring->pos.pad = rand() % 280 + 68;
            ring->u.ray.direction.vx = rand() % 0x1000 - 0x800;
            ring->u.ray.direction.vy = rand() % 0x1000 - 0x800;
            ring->u.ray.direction.vz = rand() % 0x1000 - 0x800;
            VectorNormal(&ring->u.ray.direction, &ring->u.ray.direction);
            scale = 0x2580;
            ring->u.ray.width = (scale * (rand() % 0x600 + 0xA00)) >> 12;
            ring->u.ray.length = ring->u.ray.width;
        }
    }
    if (effect->frame == 0 && effect->u.attack.target >= 3) {
        rock = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        rock->pos = effect->pos;
        rock->pos.vy = 0;
        rock->u.ring.angle = rand() % 0x1000;
        rock->u.ring.spin = rand() % 220 + 240;
        rock->u.ring.size = (((effect->u.attack.target - 2) * 200 + 1300) << 12) / 1000;
        rock->u.ring.shrink = rock->u.ring.size / 7;
    }
    if (effect->frame == 0 && effect->u.attack.target >= 3) {
        size = effect->u.attack.target * 16 + 200;
        for (i = 0; i < effect->u.attack.target + 8; i++) {
            spray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            spray->pos.vx = effect->pos.vx + rand() % 1800 - 900;
            spray->pos.vy = -(rand() % 780 + 70 + (effect->u.attack.target - 2) * 30);
            spray->pos.vz = effect->pos.vz + rand() % 1800 - 900;
            spray->u.rock.fall = -(rand() % 98 + 16 + (effect->u.attack.target - 2) * 10);
            spray->u.rock.angleX = spray->u.rock.angleZ = rand() % 0x1000;
            spray->u.rock.spinX = rand() % 72 + 96;
            spray->u.rock.spinZ = rand() % 128 + 74;
            scale = (size << 12) / 600;
            spray->u.rock.size = (scale * (rand() % 0xA00 + 0x500)) >> 12;
            spray->u.rock.model = rand() % 4;
        }
    }
    if (effect->frame >= 0 && effect->frame < 3 && effect->u.attack.target >= 3) {
        g_BattleWorldView.u.trans.vy = ((effect->frame + 1) & 1) * 140;
    }
    if (effect->frame >= 3) {
        g_BattleWorldView.u.trans.vy = 0;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
