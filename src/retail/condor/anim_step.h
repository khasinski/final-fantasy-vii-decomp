#ifndef CONDOR_ANIM_STEP_H
#define CONDOR_ANIM_STEP_H

#include "condor.h"

// Goes on in the script of the movement and shows the frame it names. Each step has
// the frame and how long it stays; 0xFFFE starts again and 0xFFFF ends the script.
static inline u16 CondorReadAnimStep(CondorUnit* unit, u8* data) {
    u16 step;
    s32 frame;
    s32 place;

    place = (u16)(unit->animScript + unit->animPos);
    step = *(u16*)(data + place);
    if (step == 0xFFFF) {
        unit->frameTimer = CONDOR_ANIM_OVER;
        CondorShowUnitFrame(unit);
        return 0;
    }
    if (step == 0xFFFE) {
        unit->animPos = 0;
        place = unit->animScript;
        step = *(u16*)(data + place);
    }
    frame = step & 0xFF;
    if (step & 0x80) {
        frame = 0;
    }
    unit->frame = frame;
    unit->frameTimer = step >> 8;
    if (!(step & 0x80)) {
        CondorShowUnitFrame(unit);
    }
    unit->animPos += 2;
    return step;
}

#endif
