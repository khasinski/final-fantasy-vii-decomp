//! PSYQ=3.3
#include "anim_step.h"

s32 CondorResetUnitAnim(CondorUnit* unit) {
    u8* data;
    s32 place;
    s32 step;
    u16 script;

    unit->frame = 0;
    unit->frameTimer = 0;
    unit->duelStep = 0;
    unit->damage = 0;
    unit->unused2F = 0;
    unit->animPos = 0;
    data = (u8*)CONDOR_DATA;
    place = *(u16*)(data + 6) + unit->type * 16;
    place += unit->anim * 2;
    script = *(u16*)(data + place);
    unit->animScript = script;
    if ((script & 0xFF) == 0xFF) {
        return 0;
    }
    script = CondorReadAnimStep(unit, data);
    return script;
}

void CondorStepUnitAnim(CondorUnit* unit) {
    u16 light;
    u8* data;

    light = unit->flash & 0x1FF;
    if (unit->frameTimer != 0xFF) {
        data = (u8*)CONDOR_DATA;
        if (unit->frameTimer == 0) {
            if (CondorReadAnimStep(unit, data) & 0x80) {
                if (!(unit->flash & 0x200)) {
                    light += 16;
                    unit->flash = light;
                    if (light >= 0x1FF) {
                        unit->flash = 0x3FF;
                    }
                } else {
                    light -= 16;
                    unit->flash = light | 0x200;
                    if (light > 0xFEFF) {
                        unit->flash = 0;
                    }
                }
            }
        } else {
            unit->frameTimer--;
        }
    }
    unit->aimDir = unit->dir;
}
