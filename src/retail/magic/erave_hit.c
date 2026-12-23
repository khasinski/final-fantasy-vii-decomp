//! PSYQ=3.3 CC1=2.6.3
#include "erave.h"

void MagicDrawRay(void);
void MagicDrawRing(void);
void MagicDrawRock(void);

// Each hit in the row is stronger than the one before.
void MagicUpdateHit(void) {
    MagicEraveEffect* effect = CURRENT_EFFECT;
    MagicEraveEffect* child;
    MagicEraveEffect* ray;
    MagicEraveEffect* ring;
    s32 size;
    s32 scale;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpray)];
        child->pos = effect->pos;
        child->u.attack.target = effect->u.attack.target;
        if (effect->u.attack.target == 0) {
            child->u.attack.hit = -1;
        } else {
            child->u.attack.hit = effect->u.attack.hit;
        }
    }
    if (effect->u.attack.hit < 0) {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (effect->frame == 1 && effect->u.attack.target >= 2) {
        for (i = 0; i < 12; i++) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ray->pos = effect->pos;
            ray->pos.pad = rand() % 280 + 68;
            ray->u.ray.direction.vx = rand() % 0x1000 - 0x800;
            ray->u.ray.direction.vy = rand() % 0x1000 - 0x800;
            ray->u.ray.direction.vz = rand() % 0x1000 - 0x800;
            VectorNormal(&ray->u.ray.direction, &ray->u.ray.direction);
            scale = 0x2580;
            ray->u.ray.width = (scale * (rand() % 0x600 + 0xA00)) >> 12;
            ray->u.ray.length = ray->u.ray.width;
        }
    }
    if (effect->frame == 0 && effect->u.attack.target >= 3) {
        ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        ring->pos = effect->pos;
        ring->pos.vy = 0;
        ring->u.ring.angle = rand() % 0x1000;
        ring->u.ring.spin = rand() % 220 + 240;
        ring->u.ring.size = (((effect->u.attack.target - 2) * 200 + 1300) << 12) / 1000;
        ring->u.ring.shrink = ring->u.ring.size / 7;
    }
    if (effect->frame == 0 && effect->u.attack.target >= 3) {
        size = effect->u.attack.target * 16 + 200;
        for (i = 0; i < effect->u.attack.target + 8; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            child->pos.vx = effect->pos.vx + rand() % 1800 - 900;
            child->pos.vy = -(rand() % 780 + 70 + (effect->u.attack.target - 2) * 30);
            child->pos.vz = effect->pos.vz + rand() % 1800 - 900;
            child->u.rock.fall = -(rand() % 98 + 16 + (effect->u.attack.target - 2) * 10);
            child->u.rock.angleX = child->u.rock.angleZ = rand() % 0x1000;
            child->u.rock.spinX = rand() % 72 + 96;
            child->u.rock.spinZ = rand() % 128 + 74;
            scale = (size << 12) / 600;
            child->u.rock.size = (scale * (rand() % 0xA00 + 0x500)) >> 12;
            child->u.rock.model = rand() % 4;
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
