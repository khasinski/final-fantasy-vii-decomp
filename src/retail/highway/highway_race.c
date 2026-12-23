//! PSYQ=3.3

#include "highway_private.h"

const MATRIX g_HighwayIdentityMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};

void HighwayScratchpadInit(void) {
    g_HighwayCameraMatrices = &g_HighwayCameraStorage;
    g_HighwayScratchpad = HIGHWAY_SCRATCHPAD;
    g_HighwayScratchA8 = HIGHWAY_SCRATCHPAD->padA8;
    g_HighwayWorldMatrix = &HIGHWAY_SCRATCHPAD->worldMatrix;
    g_HighwayScratchBase = HIGHWAY_SCRATCHPAD;
    g_HighwaySubdivVerts[0] = &HIGHWAY_SCRATCHPAD->vertices[0];
    g_HighwaySubdivVerts[1] = &HIGHWAY_SCRATCHPAD->vertices[1];
    g_HighwaySubdivVerts[2] = &HIGHWAY_SCRATCHPAD->vertices[2];
    g_HighwaySubdivVerts[3] = &HIGHWAY_SCRATCHPAD->vertices[3];
    g_HighwaySubdivVerts[4] = &HIGHWAY_SCRATCHPAD->vertices[4];
    g_HighwaySubdivVerts[5] = &HIGHWAY_SCRATCHPAD->vertices[5];
    g_HighwaySubdivVerts[6] = &HIGHWAY_SCRATCHPAD->vertices[6];
    g_HighwaySubdivVerts[7] = &HIGHWAY_SCRATCHPAD->vertices[7];
    g_HighwaySubdivVerts[8] = &HIGHWAY_SCRATCHPAD->vertices[8];
    g_HighwaySubdivVerts[9] = &HIGHWAY_SCRATCHPAD->vertices[9];
    g_HighwaySubdivVerts[10] = &HIGHWAY_SCRATCHPAD->vertices[10];
    g_HighwaySubdivSxy[0] = &HIGHWAY_SCRATCHPAD->screenXY[0];
    g_HighwaySubdivSxy[1] = &HIGHWAY_SCRATCHPAD->screenXY[1];
    g_HighwaySubdivSxy[2] = &HIGHWAY_SCRATCHPAD->screenXY[2];
    g_HighwaySubdivSxy[3] = &HIGHWAY_SCRATCHPAD->screenXY[3];
    g_HighwaySubdivSxy[4] = &HIGHWAY_SCRATCHPAD->screenXY[4];
    g_HighwaySubdivSxy[5] = &HIGHWAY_SCRATCHPAD->screenXY[5];
    g_HighwaySubdivSxy[6] = &HIGHWAY_SCRATCHPAD->screenXY[6];
    g_HighwaySubdivSxy[7] = &HIGHWAY_SCRATCHPAD->screenXY[7];
    g_HighwaySubdivSxy[8] = &HIGHWAY_SCRATCHPAD->screenXY[8];
    g_HighwaySubdivSxy[9] = &HIGHWAY_SCRATCHPAD->screenXY[9];
    g_HighwaySubdivSxy[10] = &HIGHWAY_SCRATCHPAD->screenXY[10];
    RotMatrix(&g_HighwayCameraBaseRotation, &g_HighwayCameraMatrices->view);
    RotMatrix(&g_HighwayCameraBaseRotation, &g_HighwayCameraMatrices->translation);
    RotMatrix(&g_HighwayCameraBaseRotation, &g_HighwayCameraMatrices->rotation);
    TransMatrix(&g_HighwayCameraMatrices->view, &g_HighwayCameraBaseOffset);
    TransMatrix(&g_HighwayCameraMatrices->translation, &g_HighwayCameraBaseOffset);
    TransMatrix(&g_HighwayCameraMatrices->rotation, &g_HighwayCameraBaseOffset);
    TransMatrix(&g_HighwayCameraMatrices->roll, &g_HighwayCameraBaseOffset);
    RotMatrix(&g_HighwayCameraBaseRotation, &g_HighwayCameraSpaceMatrix);
    TransMatrix(&g_HighwayCameraSpaceMatrix, &g_HighwayCameraBaseOffset);
}

void HighwayBackdropsInit(void) {
    g_HighwayBackdropNode0 = HighwayNodeAlloc(0xAE, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayBackdropNode1 = HighwayNodeAlloc(0xA5, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayBackdropNode2 = HighwayNodeAlloc(0xA3, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayBackdropNode3 = HighwayNodeAlloc(0xA7, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
}

void HighwayBackdropsDraw(HighwayBuffer* db) {
    if (g_HighwayBackdropOn0 == 1) {
        HighwayDrawTexturedBackdrop(db, g_HighwayBackdropNode0, -500);
    }
    if (g_HighwayBackdropOn1 == 1) {
        HighwayDrawTexturedBackdrop(db, g_HighwayBackdropNode1, -300);
    }
    if (g_HighwayBackdropOn2 == 1) {
        HighwayDrawTexturedBackdrop(db, g_HighwayBackdropNode2, 0);
    }
    if (g_HighwayBackdropOn3 == 1) {
        HighwayDrawShadedBackdrop(db, g_HighwayBackdropNode3, -500);
    }
}

void HighwayRaceInit(void) {
    MATRIX light;
    s32 i;

    light = g_HighwayIdentityMatrix;
    SetLightMatrix(&light);
    SetFogNearFar(g_HighwayFogNear, g_HighwayFogFar, 300);
    g_HighwayFogNear = 6500;
    g_HighwayFogFar = 11500;
    g_HighwayFarLimit0 = 16800;
    g_HighwayFarLimit1 = 20300;
    g_HighwaySpeed = 0x7A;
    g_HighwayInitialSpeed = 0x80;
    g_HighwayExit = 0;
    g_HighwayRaceResetFlag = 0;
    g_HighwayEnemiesDisabled = 0;
    g_HighwayDistance = 0;
    g_HighwayTrackSegment = 0;
    g_HighwaySegmentFrac = 0;
    g_HighwaySegmentsCrossed = 0;
    g_HighwaySegmentReset = 0;
    g_HighwayEngineVolume = 0;
    g_HighwayEngineReset = 0;
    g_HighwayEnemyEngineVolume = 0;
    g_HighwayEngineVolumeCopy = 0;
    g_HighwayCrashSfxCooldown = 0;
    g_HighwayActionSfxCooldown = 0;
    g_HighwayGauges[0].maxHp = 0xFFFF;
    g_HighwayGauges[2].maxHp = 0xFFFF;
    g_HighwayGauges[4].maxHp = 0xFFFF;
    g_HighwayGauges[1].maxHp = 0xFFFF;
    g_HighwayGauges[3].maxHp = 0xFFFF;
    for (i = 0; i < LEN(g_HighwayGauges); i++) {
        g_HighwayGauges[i].damage = 0;
        g_HighwayGauges[i].reserved = 0;
        g_HighwayGauges[i].flash = 0;
        g_HighwayGauges[i].iconState = 1;
        g_HighwayGauges[i].hp = g_HighwayGauges[i].maxHp;
    }
    g_HighwayStoryEnding = 0;
    g_HighwayArcadeFinish = 0;
    g_HighwayBackdropOn0 = 0;
    g_HighwayBackdropOn1 = 0;
    g_HighwayBackdropOn2 = 0;
    g_HighwayBackdropOn3 = 0;
    g_HighwayCameraRolled = 0;
    g_HighwayFadeLevel = 0;
    g_HighwayFadeMode = HIGHWAY_FADE_START_IN;
    g_HighwayOtOffset = 0;
    if (!g_HighwayArcadeMode) {
        g_HighwayEvents = g_HighwayCourses[0].events;
    }
    if (g_HighwayArcadeMode == 1) {
        g_HighwayEvents = g_HighwayCourses[1].events;
    }
}

// Load the overlay's files from disc and wait for each read.
void HighwayLoadAssets(void) {
    SystemLoadFileBySector(g_HighwayAssetFiles[0].loc, g_HighwayAssetFiles[0].len, (u_long*)0x80120000, NULL);
    while (SystemCdromReadChain())
        ;
    HighwayTexturesInit();
    HighwayRoadUvInit();
    SystemLoadFileBySector(g_HighwayAssetFiles[1].loc, g_HighwayAssetFiles[1].len, (u_long*)0x801A0000, NULL);
    while (SystemCdromReadChain())
        ;
    SystemLoadFileBySector(g_HighwayAssetFiles[2].loc, g_HighwayAssetFiles[2].len, (u_long*)0x80120000, NULL);
    while (SystemCdromReadChain())
        ;
}

// Same as JetAudioFadeOut.
void HighwayAudioFadeOut(void) {
    g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
    g_AkaoCmd.params[0] = 0xF0;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SLIDE_ALL_VOL_BALANCE;
    g_AkaoCmd.params[0] = 0xF0;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
}

// Reset the volumes and start the music.
void HighwayAudioInit(void) {
    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SET_ALL_VOL_BALANCE;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = g_HighwayMusicAddr;
    AkaoExec();
}

// The crash and action slots stay busy for the frames of the cooldown. A negative cooldown plays the sound even if the
// slot is busy.
void HighwayPlaySfx(s32 soundId, s32 slot, s32 cooldown) {
    s32 busy;

    busy = 0;
    if (slot == HIGHWAY_SFX_CRASH && g_HighwayCrashSfxCooldown > 0) {
        busy = 1;
    }
    if (slot == HIGHWAY_SFX_ACTION && g_HighwayActionSfxCooldown > 0) {
        busy = 1;
    }
    if (slot == HIGHWAY_SFX_CRASH && cooldown < 0) {
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        g_AkaoCmd.params[0] = 0;
        g_AkaoCmd.params[1] = soundId;
        AkaoExec();
        busy = 0;
    }
    if (slot == HIGHWAY_SFX_ACTION && cooldown < 0) {
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
        g_AkaoCmd.params[0] = 0;
        g_AkaoCmd.params[1] = soundId;
        AkaoExec();
        busy = 0;
    }
    if (busy != 1) {
        if (slot == HIGHWAY_SFX_CRASH) {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        }
        if (slot == HIGHWAY_SFX_ACTION) {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
        }
        if (slot == HIGHWAY_SFX_ENEMY_ENGINE) {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
        }
        if (slot == HIGHWAY_SFX_PLAYER_ENGINE) {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
        }
        g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
        g_AkaoCmd.params[1] = soundId;
        AkaoExec();
    }
    if (!busy) {
        if (slot == HIGHWAY_SFX_CRASH) {
            g_HighwayCrashSfxCooldown = cooldown;
        }
        if (slot == HIGHWAY_SFX_ACTION) {
            g_HighwayActionSfxCooldown = cooldown;
        }
    }
    if (slot == HIGHWAY_SFX_CRASH && cooldown < 0) {
        g_HighwayCrashSfxCooldown = -cooldown;
    }
    if (slot == HIGHWAY_SFX_ACTION && cooldown < 0) {
        g_HighwayActionSfxCooldown = -cooldown;
    }
}

void HighwaySetSlotPitch(s32 pitch, s32 slot) {
    if (slot == HIGHWAY_SFX_CRASH) {
        g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT2;
    }
    if (slot == HIGHWAY_SFX_ACTION) {
        g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT1;
    }
    if (slot == HIGHWAY_SFX_ENEMY_ENGINE) {
        g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT0;
    }
    if (slot == HIGHWAY_SFX_PLAYER_ENGINE) {
        g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT3;
    }
    g_AkaoCmd.params[0] = pitch;
    AkaoExec();
}

void HighwaySetSlotVolume(s32 volume, u8 slot) {
    if (slot == HIGHWAY_SFX_CRASH) {
        g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT2;
    }
    if (slot == HIGHWAY_SFX_ACTION) {
        g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT1;
    }
    if (slot == HIGHWAY_SFX_ENEMY_ENGINE) {
        g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
    }
    if (slot == HIGHWAY_SFX_PLAYER_ENGINE) {
        g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
    }
    g_AkaoCmd.params[0] = volume;
    AkaoExec();
}

void HighwaySetSlotPan(s32 pan, u8 slot) {
    if (slot == HIGHWAY_SFX_CRASH) {
        g_AkaoCmd.opcode = AKAO_SET_PAN_SLOT2;
    }
    if (slot == HIGHWAY_SFX_ACTION) {
        g_AkaoCmd.opcode = AKAO_SET_PAN_SLOT1;
    }
    if (slot == HIGHWAY_SFX_ENEMY_ENGINE) {
        g_AkaoCmd.opcode = AKAO_SET_PAN_SLOT0;
    }
    if (slot == HIGHWAY_SFX_PLAYER_ENGINE) {
        g_AkaoCmd.opcode = AKAO_SET_PAN_SLOT3;
    }
    g_AkaoCmd.params[0] = (s16)pan;
    AkaoExec();
}

void HighwayTrackAdvance(void) {
    s32 i;

    g_HighwayDistance += g_HighwaySpeed;
    g_HighwaySegmentFrac += g_HighwaySpeed;
    g_HighwaySegmentsCrossed = g_HighwaySegmentFrac >> 8;
    g_HighwaySegmentFrac &= 0xFF;
    g_HighwayTrackSegment += g_HighwaySegmentsCrossed;
    g_HighwayTrackPos = g_HighwayDistance + 0x2300;
    for (i = 0; i < g_HighwaySegmentsCrossed; i++) {
        HighwayTrackFreeSegment();
        HighwayTrackGenerateSegment();
    }
}

// Run the next scripted race event once the track has passed its segment; the list ends with segment 0xFFFF.
void HighwayEventsUpdate(void) {
    HighwayEvent* event;
    HighwayRiderState* state;

    if (g_HighwayCrashSfxCooldown > 0) {
        g_HighwayCrashSfxCooldown--;
    }
    if (g_HighwayActionSfxCooldown > 0) {
        g_HighwayActionSfxCooldown--;
    }
    event = &g_HighwayEvents[g_HighwayEventIndex];
    if (event->segment < g_HighwayTrackSegment - 45) {
        switch (event->code) {
        case HIGHWAY_EVENT_CAMERA_FLIGHT:
            HighwayCameraSetPath(5, HIGHWAY_CAMERA_PATH, 0x27100);
            break;
        case HIGHWAY_EVENT_CAMERA_WAIT_FAR:
            g_HighwayCameraFixedOffset.vx = 90;
            g_HighwayCameraFixedOffset.vy = 180;
            g_HighwayCameraMode = HIGHWAY_CAMERA_FIXED;
            g_HighwayCameraFixedPos = g_HighwayTrackPos + 0x29E0;
            break;
        case HIGHWAY_EVENT_CAMERA_WAIT_NEAR:
            g_HighwayCameraFixedOffset.vx = 90;
            g_HighwayCameraFixedOffset.vy = 180;
            g_HighwayCameraMode = HIGHWAY_CAMERA_FIXED;
            g_HighwayCameraFixedPos = g_HighwayTrackPos + 0x14F0;
            break;
        case HIGHWAY_EVENT_CAMERA_FOLLOW:
            g_HighwayCameraMode = HIGHWAY_CAMERA_FOLLOW;
            break;
        case HIGHWAY_EVENT_BACKDROP0_OFF:
            g_HighwayBackdropOn0 = 0;
            break;
        case HIGHWAY_EVENT_BACKDROP0_ON:
            g_HighwayBackdropOn0 = 1;
            break;
        case HIGHWAY_EVENT_BACKDROP1_OFF:
            g_HighwayBackdropOn1 = 0;
            break;
        case HIGHWAY_EVENT_BACKDROP1_ON:
            g_HighwayBackdropOn1 = 1;
            break;
        case HIGHWAY_EVENT_BACKDROP2_OFF:
            g_HighwayBackdropOn2 = 0;
            break;
        case HIGHWAY_EVENT_BACKDROP2_ON:
            g_HighwayBackdropOn2 = 1;
            break;
        case HIGHWAY_EVENT_BACKDROP3_OFF:
            g_HighwayBackdropOn3 = 0;
            break;
        case HIGHWAY_EVENT_BACKDROP3_ON:
            g_HighwayBackdropOn3 = 1;
            break;
        case HIGHWAY_EVENT_ENEMIES_RETREAT:
            g_HighwayRiders[2].state.enemy.retreating = 1;
            g_HighwayRiders[3].state.enemy.retreating = 1;
            g_HighwayRiders[4].state.enemy.retreating = 1;
            g_HighwayEnemiesDisabled = 1;
            break;
        case HIGHWAY_EVENT_BOSS_APPEARS:
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_NULL;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_126;
            AkaoExec();
            g_HighwayRiders[5].state.common.status = HIGHWAY_RIDER_RIDING;
            break;
        case HIGHWAY_EVENT_STORY_ENDING:
            state = &g_HighwayRiders[0].state;
            state->player.crashTimer = 0;
            state->common.pathOriginX = -0xC800;
            state->common.pathOriginZ = 0x38400;
            HighwayRiderSetPath(0, 7);
            state = &g_HighwayRiders[5].state;
            state->common.pathOriginX = 0xAA00;
            state->common.pathOriginZ = 0x1F400;
            state->common.status = HIGHWAY_RIDER_SCRIPTED;
            HighwayRiderSetPath(5, 6);
            state = &g_HighwayRiders[1].state;
            state->common.pathOriginX = -0xB400;
            state->common.pathOriginZ = 0x5DC00;
            state->common.status = HIGHWAY_RIDER_SCRIPTED;
            HighwayRiderSetPath(1, 8);
            HighwayCameraSetPath(2, HIGHWAY_CAMERA_PATH, 0x10000);
            g_HighwayInputDisabled = 1;
            g_HighwayStoryEnding = 1;
            g_HighwayEndingTimer = 0;
            break;
        case HIGHWAY_EVENT_ARCADE_FINISH:
            if (!g_HighwayArcadeFinish) {
                g_HighwayRiders[0].state.common.nodeCount--;
                g_HighwayRiders[0].state.player.crashTimer = 0x4A;
                g_HighwayRiders[1].state.truck.finishTimer = 0x31;
                HighwayCameraSetPath(9, HIGHWAY_CAMERA_PATH, 0x10000);
                g_HighwayInputDisabled = 1;
                g_HighwayArcadeFinish = 1;
                g_HighwayEndingTimer = 0;
                g_HighwayBanner = HIGHWAY_BANNER_FINISH;
            }
            break;
        case HIGHWAY_EVENT_BANNER1_ON:
            g_HighwayBanner = HIGHWAY_BANNER_1;
            break;
        case HIGHWAY_EVENT_BANNER3_ON:
            g_HighwayBanner = HIGHWAY_BANNER_3;
            break;
        case HIGHWAY_EVENT_BANNER_OFF:
            g_HighwayBanner = HIGHWAY_BANNER_NONE;
            break;
        case HIGHWAY_EVENT_CENTER_PLAYER:
            g_HighwayRiders[0].state.common.status = HIGHWAY_RIDER_SCRIPTED;
            break;
        }
        g_HighwayEventIndex++;
    }
    if (g_HighwayArcadeFinish) {
        if (g_HighwayEndingTimer >= 6) {
            if (g_HighwaySpeed > 0) {
                g_HighwaySpeed -= 10;
            }
            if (g_HighwaySpeed < 0) {
                g_HighwaySpeed = 0;
            }
        }
        if (g_HighwayEndingTimer == 265) {
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 0xF0;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SLIDE_ALL_VOL_BALANCE;
            g_AkaoCmd.params[0] = 0xF0;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        if (g_HighwayEndingTimer == 5) {
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
            g_AkaoCmd.params[0] = 0x7F;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
            g_AkaoCmd.params[0] = 0x7F;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT0;
            g_AkaoCmd.params[0] = 1;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT3;
            g_AkaoCmd.params[0] = 1;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_241;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_241;
            AkaoExec();
            g_HighwayRiders[0].state.common.z -= 0x2800;
            g_HighwayRiders[1].state.common.z += 0x6400;
        }
        if (g_HighwayEndingTimer == 25) {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_NULL;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_NULL;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
            g_AkaoCmd.params[0] = 0;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
            g_AkaoCmd.params[0] = 0;
            AkaoExec();
        }
        if (g_HighwayEndingTimer == 330) {
            g_HighwayFadeMode = HIGHWAY_FADE_START_OUT;
        }
        if (g_HighwayEndingTimer == 400) {
            g_HighwayExit = 1;
        }
        g_HighwayEndingTimer++;
    }
    if (g_HighwayStoryEnding) {
        if (g_HighwayEndingTimer >= 221) {
            g_HighwayRiders[5].state.boss.animationTick++;
        }
        if (g_HighwayEndingTimer >= 181) {
            if (g_HighwaySpeed > 0) {
                g_HighwaySpeed -= 3;
            }
            if (g_HighwaySpeed < 0) {
                g_HighwaySpeed = 0;
            }
        }
        if (g_HighwayEndingTimer == 315) {
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 0xF0;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SLIDE_ALL_VOL_BALANCE;
            g_AkaoCmd.params[0] = 0xF0;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        if (g_HighwayEndingTimer == 184) {
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
            g_AkaoCmd.params[0] = 0x7F;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
            g_AkaoCmd.params[0] = 0x7F;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT0;
            g_AkaoCmd.params[0] = 1;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_PITCH_SLOT3;
            g_AkaoCmd.params[0] = 1;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_241;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_241;
            AkaoExec();
        }
        if (g_HighwayEndingTimer == 203) {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_NULL;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = SFX_NULL;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
            g_AkaoCmd.params[0] = 0;
            AkaoExec();
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
            g_AkaoCmd.params[0] = 0;
            AkaoExec();
        }
        if (g_HighwayEndingTimer == 380) {
            g_HighwayFadeMode = HIGHWAY_FADE_START_OUT;
        }
        if (g_HighwayEndingTimer == 450) {
            g_HighwayExit = 1;
        }
        g_HighwayEndingTimer++;
    }
}
