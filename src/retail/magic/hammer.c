// Included by hanmmer.c and toybox.c, which define HAMMER_EFFECT, the type of its slot, HAMMER_MODEL and
// HAMMER_HIT().

#define HAMMER_FRAMES 26
#define GROW_FRAMES 8
#define SWING_START 10
#define SWING_END 14
#define IMPACT_FRAME 16

// Grows in front of the target (toybox: on the side of the caster), then swings down on it.
void MagicDrawHammer(void) {
    HAMMER_EFFECT* effect = CURRENT_EFFECT;
    SVECTOR swing;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX facing;
    VECTOR scale;

    swing.vx = 0;
    swing.vy = 0;
    swing.vz = effect->angle;
    RotMatrix(&swing, &matrix);
    offset.vx = effect->offset;
    offset.vy = 0;
    offset.vz = 0;
    rotation.vx = 0;
    rotation.vy = effect->yaw + 0x400;
    rotation.vz = 0;
    RotMatrix(&rotation, &facing);
    MulMatrix0(&facing, &matrix, &matrix);
    ApplyMatrix(&facing, &offset, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy - effect->fall;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = HAMMER_MODEL;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= HAMMER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == IMPACT_FRAME) {
            HAMMER_HIT();
        }
        if (effect->frame >= SWING_START && effect->frame < SWING_END) {
            effect->angle += effect->spin;
        }
        if (effect->frame < GROW_FRAMES) {
            effect->size += effect->growth;
        }
        effect->frame++;
    }
}
