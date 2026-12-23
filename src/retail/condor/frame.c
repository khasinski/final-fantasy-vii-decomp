//! PSYQ=3.3
#include "music.h"

// A frame of the battle, and how it ends.

// Runs when a file has been read; there is nothing to do.
void CondorFileLoaded(void) {
}

// Stops the sounds and the battle for its last banner.
void CondorStopBattleSfx(void) {
    CONDOR_STOP_CHANNEL(CONDOR_SOUND_CHANNEL1);
    CONDOR_STOP_CHANNEL(CONDOR_SOUND_CHANNEL2);
    CONDOR_STOP_CHANNEL(CONDOR_SOUND_CHANNEL3);
    CONDOR_STOP_CHANNEL(CONDOR_SOUND_CHANNEL4);
    g_CondorCurUnit = -1;
    g_CondorPauseFlag = 1;
    g_CondorIntroStep = 0;
    g_CondorBannerY = -32;

    CondorDarkenMap();
}

void CondorStartDefeat(void) {
    u32 offset;
    u32 offset2;
    u8* file;

    CondorStopBattleSfx();
    g_CondorUploadTextId = CONDOR_TEXT_DEFEAT;
    if (g_CondorStageId == 6) {
        file = (u8*)CONDOR_SOUNDS;
        offset = CondorAlign(((u32*)CONDOR_SOUNDS)[CONDOR_MUSIC_LAST_DEFEAT]);
        g_CondorSoundCmd = CONDOR_SOUND_MUSIC;
        g_CondorSoundParam1 = (s32)(file + offset);
    } else {
        offset2 = CondorAlign(((u32*)CONDOR_SOUNDS)[CONDOR_MUSIC_DEFEAT]);
        g_CondorSoundCmd = CONDOR_SOUND_MUSIC;
        g_CondorSoundParam1 = CONDOR_SOUNDS + offset2;
    }
    AkaoExec();
    g_CondorSubMode = CONDOR_MODE_DEFEAT;
}

// Uploads what has changed, shows the frame that was drawn and prepares the next one.
void CondorSwapFrame(void) {
    s16 textId;

    if (g_CondorUploadPopups != 0) {
        g_CondorUploadRect.x = 0x3C0;
        g_CondorUploadRect.y = 0xB0;
        g_CondorUploadRect.w = 0x40;
        g_CondorUploadPopups = 0;
        g_CondorUploadRect.h = 8;
        LoadImage(&g_CondorUploadRect, g_CondorPopupImage);
    }

    textId = g_CondorUploadTextId;
    if (textId != CONDOR_NO_TEXT) {
        g_CondorUploadRect.x = 0x3C0;
        g_CondorUploadRect.y = 0xE0;
        g_CondorUploadRect.w = 0x40;
        g_CondorUploadRect.h = 0x10;
        if (textId < 16) {
            LoadImage(&g_CondorUploadRect, (u32*)((s32)CONDOR_TEXTS + (textId << 11)));
        } else {
            LoadImage(&g_CondorUploadRect, (u32*)(CONDOR_MORE_TEXTS | ((textId & 0xF) << 11)));
        }
        g_CondorUploadTextId = CONDOR_NO_TEXT;
    }

    g_CondorVSync1 = VSync(1);
    DrawSync(0);
    g_CondorVSync0 = VSync(0);

    PutDrawEnv((g_CondorFrameCount & 1) ? &g_CondorBuffers[0].draw : &g_CondorBuffers[1].draw);
    PutDispEnv((g_CondorFrameCount & 1) ? &g_CondorBuffers[0].disp : &g_CondorBuffers[1].disp);

    if (g_CondorDebugMode == 2 || g_CondorSubMode == CONDOR_MODE_PICTURE) {
        ClearImage((g_CondorFrameCount & 1) ? &g_CondorBuffers[0].draw.clip : &g_CondorBuffers[1].draw.clip, 0, 0,
                   0x30);
    }

    DrawOTag(g_CondorDrawBuf->ot + 0xFFF);
    g_CondorFrameCount++;
    g_CondorAnimTick++;
    if (g_CondorDebugMode != 0) {
        CondorUpdateDebugTri();
    }

    if (g_CondorDrawBuf == &g_CondorBuffers[0]) {
        g_CondorDrawBuf = &g_CondorBuffers[1];
        g_CondorBufIdx = 1;
    } else {
        g_CondorDrawBuf = &g_CondorBuffers[0];
        g_CondorBufIdx = 0;
    }

    ClearOTagR(g_CondorDrawBuf->ot, 0x1000);
    CondorUpdateColorQueue();
}

void CondorUpdateFrame(void) {
    s32 i;
    CondorUnit* unit;

    CondorSwapFrame();
    switch (g_CondorSubMode) {
    case CONDOR_MODE_TO_UNIT:
    case CONDOR_MODE_FROM_GOAL:
    case CONDOR_MODE_RING:
    case CONDOR_MODE_PLACE:
    case CONDOR_MODE_TURN:
        break;
    default:
        if ((g_CondorPauseFlag | g_CondorSubMode) == 0 && g_CondorUiState < CONDOR_UI_COMMANDS) {
            g_CondorFrameTimer++;
            if (g_CondorFrameTimer >= 60 * 60) {
                g_CondorFrameTimer = 0;
                g_CondorMinuteTimer++;
            }
            CondorSpawnNextEnemy();
            if (g_CondorSpawnPending != 0) {
                g_CondorSpawnPending = 0;
                if (g_CondorSubMode == CONDOR_MODE_BATTLE && g_CondorNotice == 0) {
                    if (g_CondorAllyCount <= CONDOR_ALLIES) {
                        g_CondorSoundCmd = CONDOR_SOUND_CHANNEL2;
                        g_CondorSoundParam1 = CONDOR_PAN_MIDDLE;
                        g_CondorSoundParam2 = 0;
                        AkaoExec();
                        if (CondorOpenRing() == 1) {
                            CondorChangeLight(CONDOR_LIGHT_FULL);
                            g_CondorPauseFlag = 0;
                        }
                    } else {
                        CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
                    }
                }
            }
        }
        if (g_CondorSubMode != CONDOR_MODE_PAUSE && g_CondorNotice == 0) {
            if (g_CondorBattleState != CONDOR_BATTLE_PLACING) {
                CondorUpdateAllUnits();
                CondorUpdateProjectiles();
            } else {
                unit = g_CondorUnits;
                for (i = 0; i < CONDOR_FIGHTERS; i++, unit++) {
                    if (unit->flags != 0) {
                        CondorStepUnitAnim(unit);
                    }
                }
            }
        }
        break;
    }

    if (g_CondorSubMode == CONDOR_MODE_BATTLE) {
        if (g_CondorNotice == 0 && g_CondorBattleState != CONDOR_BATTLE_PLACING) {
            if (g_CondorEnemyCount == 0 && g_CondorOutcome == 0) {
                g_CondorOutcome = CONDOR_WON;
            }
            if (g_CondorAllyCount == 0 && g_CondorOutcome == 0 && (u32)g_CondorFunds < CONDOR_LOWEST_COST) {
                g_CondorOutcome = CONDOR_LOST;
            }
        }
        if (g_CondorSubMode == CONDOR_MODE_BATTLE && g_CondorNotice == 0) {
            if (g_CondorOutcome == CONDOR_WON) {
                u8* file;
                u32 offset;

                CondorStopBattleSfx();
                file = (u8*)CONDOR_SOUNDS;
                offset = *(u32*)(CONDOR_SOUNDS + CONDOR_MUSIC_VICTORY * 4);
                g_CondorUploadTextId = CONDOR_TEXT_VICTORY;
                if (offset & 3) {
                    offset &= ~3;
                    offset += 4;
                }
                g_CondorSoundCmd = CONDOR_SOUND_MUSIC;
                g_CondorSoundParam1 = (s32)(file + offset);
                AkaoExec();
                g_CondorSubMode = CONDOR_MODE_VICTORY;
            }
            if (g_CondorOutcome == CONDOR_LOST) {
                CondorStartDefeat();
            }
        }
    }

    CondorDrawScene();
}
