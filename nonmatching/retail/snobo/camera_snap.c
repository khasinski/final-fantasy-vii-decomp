//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "../../../src/retail/snobo/camera.h"

// SNOBO 0x4d38 and SNOBO2 0x5f00 (with SNOW_SECOND_COURSE), 892 bytes; this gives 884. Everything agrees but the
// limit of the turn: the original keeps "sra 20", "sll 16", "sra 16" for the shifted speed and the compiler joins ours
// into one "sra 20". No difference: s16, u16, s32 and u32 temporaries, copies through a second s16, reuse of a
// variable of the second half, inline functions, a block of its own, another order of the angle and the limit.
// The three instructions and the right size come back when the s16 is set in two branches with the same code, which
// the compiler merges later without a trace; then only "sra 16" comes too early and v0 stands for v1. The order
// of the original needs the load, the shifts and the comparison in one block, with the s16 still in use after the
// first "sll 16". So look for a second use of the s16 that disappears after the combine pass.

void SnowSnapCamera(SnowCamWork* work) {
    s32 value;
    s32 offset;
    s16 step;
    s32 current;
    SVECTOR* rot;

    if (g_SnowSegment < 0) {
        return;
    }
    rot = &g_SnowCamRig.rot;
    switch (g_SnowCameraTurns[g_SnowRider.state.bytes[0]]) {
    case SNOW_CAMERA_BEHIND_RIDER:
        if (g_SnowRider.speed > 0x80) {
            value = ratan2(-g_SnowRider.velocityX, -g_SnowRider.velocityZ) & 0xFFF;
        } else {
        case SNOW_CAMERA_ALONG_COURSE:
            value = g_SnowTrackYaw;
        }
        offset = (value - g_SnowTrackYaw) & 0xFFF;
        if (offset > 0x400 && offset < 0xC00) {
            value = (value + 0x800) & 0xFFF;
        }
        offset = (value - g_SnowTrackYaw) & 0xFFF;
        if (offset > 0x200 && offset < 0x800) {
            value = g_SnowTrackYaw + 0x200;
        } else if (offset > 0x800 && offset < 0xE00) {
            value = g_SnowTrackYaw - 0x200;
        }
        offset = (s16)(g_SnowRider.speed >> 4);
        step = (0x800 - value) & 0xFFF;
        if (offset < 4) {
            offset = 4;
        }
        rot->vy = SnowStepAngle(step, rot->vy, offset);
    }
    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_STEEP) {
        value = SNOW_STEEP_PITCH;
    } else if (g_SnowRider.airborneTicks > 8) {
        value = 0x80;
    } else {
        value = g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment]].slope * 3;
    }
    value += 0x40;
    current = rot->vx;
    value -= current;
    if (value != 0) {
        if (value > 0) {
            rot->vx = current + 4;
        } else {
            rot->vx = current - 4;
        }
    }
    rot->vz = 0;
    RotMatrix(&g_SnowCamRig.rot, &g_SnowCamMat);
    ApplyMatrixSV(&g_SnowCamMat, &g_SnowCamRig.offset, &work->target);
    g_SnowCamMat.t[0] = -work->target.vx;
    g_SnowCamMat.t[1] = 0x80 - work->target.vy;
    g_SnowCamMat.t[2] = 0x140 - work->target.vz;

    work->target.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    work->target.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    work->target.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SetGeomOffset(0, 0);
    SetGeomScreen(0xA0);
    SetRotMatrix(&g_SnowCamMat);
    SetTransMatrix(&g_SnowCamMat);
    gte_ldv0(&work->target);
    gte_rtps();
    gte_stsxy(&work->screen);
    // Keep the rider in the lower half of the screen.
    value = work->screen.vy;
    if (value < 0) {
        value = -value;
    } else if (value > 0x40) {
        value = (0x40 - value) * 2;
    } else {
        value = 0;
    }
    g_SnowCamMat.t[1] += value;
}
