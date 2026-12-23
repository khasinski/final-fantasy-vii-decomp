//! PSYQ=3.3 CC1=2.6.3
#include "erave.h"

void MagicDrawRay(void) {
    MATRIX matrix;
    VECTOR scale;
    VECTOR direction;
    VECTOR axis;
    MagicEraveEffect* effect = CURRENT_EFFECT;

    direction = effect->u.ray.direction;
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicRayAxis, &direction, &axis), &matrix, &axis);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->u.ray.width;
    scale.vy = effect->u.ray.length;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicRaySprite.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRaySprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += (effect->pos.pad * direction.vx) >> 12;
        effect->pos.vy += (effect->pos.pad * direction.vy) >> 12;
        effect->pos.vz += (effect->pos.pad * direction.vz) >> 12;
        effect->pos.pad -= effect->pos.pad >> 4;
        effect->u.ray.length += effect->u.ray.length >> 4;
        effect->frame++;
    }
}

void MagicDrawRing(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicEraveEffect* effect = CURRENT_EFFECT;

    rotation.vx = 0;
    rotation.vy = effect->u.ring.angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->u.ring.size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    ERAVE_MODEL->model = g_MagicRingModel;
    ERAVE_MODEL->flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    ERAVE_MODEL->color = 0x80;
    ERAVE_MODEL->uvOffset = 0;
    ERAVE_MODEL->tpage = 0x20;
    ERAVE_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(ERAVE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->u.ring.angle += effect->u.ring.spin;
        effect->u.ring.spin -= effect->u.ring.spin >> 5;
        effect->u.ring.size -= effect->u.ring.shrink;
        effect->u.ring.shrink -= effect->u.ring.shrink >> 4;
        if (effect->u.ring.size < 0) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicDrawRock(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicEraveEffect* effect = CURRENT_EFFECT;

    rotation.vx = effect->u.rock.angleX;
    rotation.vy = 0;
    rotation.vz = effect->u.rock.angleZ;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->u.rock.size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    ERAVE_MODEL->model = g_MagicRockModels[effect->u.rock.model];
    ERAVE_MODEL->flags = 0;
    ERAVE_MODEL->color = 0x80;
    ERAVE_MODEL->uvOffset = 0;
    ERAVE_MODEL->tpage = 0x20;
    ERAVE_MODEL->clut = 0;
    if (effect->frame >= 10) {
        ERAVE_MODEL->flags = MODEL_SEMI_TRANS;
        ERAVE_MODEL->color = 0x80 - (effect->frame - 10) * 21;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(ERAVE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->u.rock.fall;
        effect->u.rock.angleX += effect->u.rock.spinX;
        effect->u.rock.angleZ += effect->u.rock.spinZ;
        effect->u.rock.fall += effect->u.rock.fall / 7;
        effect->frame++;
    }
}
