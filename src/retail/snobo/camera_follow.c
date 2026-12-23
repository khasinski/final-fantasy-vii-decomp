//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "camera.h"

void SnowFollowCamera(SnowCamWork* work, s32 mode) {
    s16 yaw;
    s16 value;
    s16 pitch;
    s16 current;
    s32 angle;
    s32 shift;
    SVECTOR* rot;
    SnowCamRig* preset;

    if (g_SnowSegment < 0) {
        return;
    }
    rot = &g_SnowCamRig.rot;
    preset = &g_SnowCamPreset;
    if (mode == 1) {
        g_SnowCamRig.rot.vy = SnowStepAngle((-g_SnoboTrackYaw + g_SnowCamPreset.rot.vy) & 0xFFF, g_SnowCamRig.rot.vy, 0x40);
    } else {
        switch (g_SnowCameraTurns[g_SnowRider.state.bytes[0]]) {
        case SNOW_CAMERA_BEHIND_RIDER:
            if (g_SnowRider.speed > 0x80) {
                yaw = ratan2(-g_SnowRider.velocityX, -g_SnowRider.velocityZ) & 0xFFF;
            } else {
            case SNOW_CAMERA_ALONG_COURSE:
                yaw = g_SnoboTrackYaw;
            }
            value = (yaw - g_SnoboTrackYaw) & 0xFFF;
            if (value > 0x400 && value < 0xC00) {
                yaw = (yaw + 0x800) & 0xFFF;
            }
            value = (yaw - g_SnoboTrackYaw) & 0xFFF;
            if (value > 0x200 && value < 0x800) {
                yaw = g_SnoboTrackYaw + 0x200;
            } else if (value > 0x800 && value < 0xE00) {
                yaw = g_SnoboTrackYaw - 0x200;
            }
            value = g_SnowRider.speed >> 4;
            if (value < 4) {
                value = 4;
            }
            yaw = (0x800 - yaw) & 0xFFF;
            rot->vy = SnowStepAngle(yaw, rot->vy, value);
        }
    }
    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_STEEP) {
        pitch = SNOW_STEEP_PITCH;
    } else if (g_SnowRider.airborneTicks > 8) {
        pitch = 0x80;
    } else {
        pitch = g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment]].pad002[0] * 3;
    }
    pitch += preset->rot.vx;
    if (mode == 1 && (g_SnowButtons & 1)) {
        rot->vx = pitch;
    } else {
        current = rot->vx;
        pitch -= current;
        if (pitch != 0) {
            angle = current;
            if (pitch > 0) {
                angle += 4;
            } else {
                angle -= 4;
            }
            rot->vx = angle;
        }
    }
    rot->vz = preset->rot.vz;
    RotMatrix(&g_SnowCamRig.rot, &work->mat);
    ApplyMatrixSV(&work->mat, &g_SnowCamRig.offset, &work->target);
    work->mat.t[0] = preset->offset.vx - work->target.vx;
    work->mat.t[1] = preset->offset.vy - work->target.vy;
    work->mat.t[2] = preset->offset.vz - work->target.vz;

    work->target.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    work->target.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    work->target.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SetGeomOffset(0, 0);
    SetGeomScreen(0xA0);
    SetRotMatrix(&work->mat);
    SetTransMatrix(&work->mat);
    gte_ldv0(&work->target);
    gte_rtps();
    gte_stsxy(&work->screen);
    // Keep the rider in the lower half of the screen.
    shift = work->screen.vy;
    if ((s16)shift < 0) {
        shift = -shift;
    } else if ((s16)shift > 0x40) {
        shift = (0x40 - shift) * 2;
    } else {
        shift = 0;
    }
    work->mat.t[1] += (s16)shift;
    g_SnowCamMat = work->mat;
}
