//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "../../../src/retail/snobo/camera.h"

// SNOBO 0x4d38 and SNOBO2 0x5f00 (with SNOW_SECOND_COURSE), 892 bytes; this gives 888. Everything agrees but the
// limit of the turn: after "sra 20" the original widens the shifted speed again ("sll v1,v0,16", "sra a2,v1,16"),
// where this has one "move a2,v0". No difference or worse: about 4300 shapes with s16, u16 and s32 locals, inline
// functions, macros and statements in one or both arms.
// Seen in the dumps of the compiler: its combine pass joins a value only with the first use after it. The move stays
// here because the comparison is the first use. Setting an s16 to the same value in two branches gives both shifts
// and 892 bytes, but "sra a2" stands too early and v0 replaces v1, and there is no reason for such a branch.
// The original may have a second use of the "sll 16" that a later pass removes.

void SnowSnapCamera(SnowCamWork* work) {
    s32 value;
    s32 offset;
    s16 step;
    s32 limit;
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
        limit = (s16)g_SnowRider.speed >> 4;
        step = (0x800 - value) & 0xFFF;
        if (limit < 4) {
            offset = 4;
        } else {
            offset = limit;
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
