//! PSYQ=3.3
#include "combat.h"
#include "angle.h"

// Things that are thrown or let go: stones, arrows, bombs and the marks of blows.

static inline s32 CondorHasLanded(CondorUnit* unit) {
    s32 landed;

    landed = 0;
    if (unit->targetY >= unit->view.vy + 0x200) {
        if (unit->targetX == unit->pos.vx) {
            unit->vel.vx = 0;
        }
        if (unit->targetY == unit->pos.vy) {
            unit->vel.vy = 0;
        }
        if ((unit->vel.vx | unit->vel.vy) == 0) {
            landed = 1;
        }
    } else {
        landed = 1;
    }
    return landed;
}

// The bombs lie, the big stones fall and the others roll until they hit something.
s16 CondorMoveProjectile(CondorUnit* unit) {
    s16 hit;

    CondorApplyVelocity(unit);
    switch (unit->frame) {
    case 0:
    case 1:
        unit->angle.vx += 0x80;
        CondorHitEnemies(unit);
        break;
    case 2:
    case 3:
        unit->angle.vx += 0x200;
        unit->view.vy = ((s16)unit->fallSpeed >> 8) + unit->view.vy;
        unit->fallSpeed += 20;
        break;
    case 4:
    case 5:
        CondorApplyVelocity(unit);
        CondorApplyVelocity(unit);
        unit->angle.vx = 0x200;
        if (unit->hp >= 4) {
            if (unit->unitClass == 4) {
                hit = CondorHitEnemies(unit);
            } else {
                hit = CondorHitAllies(unit);
            }
            if (hit) {
                unit->hp = 2;
            }
        }
        unit->hp--;
        if (unit->hp == 0) {
            unit->flags = 0;
        }
        break;
    }
    switch (unit->frame) {
    case 0:
    case 1:
        unit->hp--;
        if (unit->hp == 0) {
            unit->flags = 0;
            unit->deadTimer = 0;
            g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL2;
            g_CondorSoundParam1 = 0x40;
            g_CondorSoundParam2 = 0;
            AkaoExec();
        }
        break;
    case 2:
    case 3:
        hit = CondorHasLanded(unit);
        if (hit) {
            unit->flags = 0;
            unit->deadTimer = 0;
            CondorAddExplosion(unit);
        }
        break;
    }
}

s16 CondorUpdateProjectiles(void) {
    CondorUnit* unit;
    CondorUnit* thrower;
    CondorUnit* owner;
    s16 i;

    if (g_CondorUiState >= 2 || g_CondorPauseFlag != 0 || g_CondorSubMode == CONDOR_MODE_RING) {
        return;
    }
    unit = &g_CondorUnits[CONDOR_FIGHTERS];
    for (i = CONDOR_FIGHTERS; i < CONDOR_UNITS; unit++, i++) {
        if (unit->flags != 0 && (unit->stepTimer--, unit->stepTimer == 0)) {
            unit->stepTimer = unit->stepReload;
            if (unit->type == CONDOR_MISSILE) {
                CondorMoveProjectile(unit);
            } else {
                if (unit->anim == CONDOR_ANIM_BLOW) {
                    thrower = &g_CondorUnits[unit->unitClass];
                    if (thrower->deadTimer != 0) {
                        unit->flags = 0;
                    }
                    if (thrower->anim != CONDOR_ANIM_ATTACK) {
                        unit->flags = 0;
                    }
                }
                if (unit->type == CONDOR_BOMB && CondorFindOverlaps(unit, CONDOR_ALLIES, CONDOR_FIGHTERS) != -1) {
                    unit->flags = 0;
                    unit->deadTimer = 0;
                    CondorAddExplosion(unit);
                    owner = &g_CondorUnits[unit->owner];
                    if (owner->flags != 0 && owner->type == CONDOR_WORKER) {
                        owner->pathPos &= 0x7F;
                    }
                }
                CondorStepUnitAnim(unit);
                if (unit->frameTimer == 0xFF) {
                    unit->flags = 0;
                    unit->deadTimer = 0;
                }
            }
        }
    }
}

// Sets the step to a vector with this angle and length.
void CondorAngleToVectorScaled(s32 angle, s16 length) {
    CondorTurnStep(angle, length);
}

static inline void CondorPlayAt(s32 bank, s32 sound, u16 x) {
    g_AkaoCmd.opcode = bank;
    g_AkaoCmd.params[0] = (x & 0x1FF) >> 2;
    g_AkaoCmd.params[1] = sound;
    AkaoExec();
}

// Puts what a unit of a kind has just thrown in its place and plays its sound.
void CondorStartProjectile(CondorUnit* owner, CondorUnit* unit) {
    u16 x;

    switch (owner->type) {
    case CONDOR_SHOOTER:
    case 19:
        unit->frame = 4;
        unit->height = 2;
        unit->width = 2;
        unit->pos.vy -= 16;
        unit->view.vy -= 16;
        x = unit->pos.vx;
        g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL3;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0;
        AkaoExec();
        g_CondorSoundCmd = CONDOR_SOUND_CHANNEL3;
        g_AkaoCmd.params[1] = 0xE4;
        g_AkaoCmd.params[0] = (x & 0x1FF) >> 2;
        AkaoExec();
        break;
    case CONDOR_STONER:
        unit->frame = 0;
        CondorPlayAt(0x29, 0xF3, unit->pos.vx);
        break;
    case CONDOR_TRISTONER:
        unit->frame = 0;
        CondorSpawnProjectile(unit, 0);
        CondorSpawnProjectile(unit, 1);
        CondorPlayAt(0x29, 0xE6, unit->pos.vx);
        break;
    case CONDOR_CATAPULT:
        unit->frame = 2;
        unit->pos.vy -= 40;
        unit->view.vy -= 40;
        CondorPlayAt(0x29, 0xE7, unit->pos.vx);
        break;
    case CONDOR_FIRE_CATAPULT:
        unit->frame = 3;
        unit->pos.vy -= 40;
        unit->view.vy -= 40;
        CondorPlayAt(0x29, 0xE7, unit->pos.vx);
        break;
    case CONDOR_MISSILE:
        if (unit->frame == 0) {
            unit->pos.vx -= 16;
            unit->view.vx -= 16;
        } else {
            unit->pos.vx += 16;
            unit->view.vx += 16;
        }
        unit->frame = 0;
        break;
    }
}
