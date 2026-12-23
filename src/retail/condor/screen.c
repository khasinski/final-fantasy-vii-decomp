//! PSYQ=3.3
#include "panel.h"

// The panel of the chosen unit, whose three lights are the lowest bits of its flags.
void CondorDrawUnitPanel(s16 x, s16 y) {
    u16 lights;

    lights = 0xFFFF - g_CondorUnits[g_CondorCurUnit].animFlags;
    CondorDrawPanel(2, x, y + 2);
    CondorDrawPanel(3, x + 10, y + 21);
    CondorSetPanelClut(22, lights & 1);
    CondorDrawPanel(22, x, y + 32);
    lights >>= 1;
    CondorSetPanelClut(23, lights & 1);
    CondorDrawPanel(23, x + 16, y + 32);
    lights >>= 1;
    CondorSetPanelClut(24, lights & 1);
    CondorDrawPanel(24, x + 32, y + 32);
    CondorSetPanelClut(4, g_CondorPanelColor + 2);
    CondorDrawPanel(4, x, y);
}

// The unit and the list of what it can do, up to three lines with the finger at one of them.
s32 CondorDrawCommands(void) {
    if (g_CondorCmdCount == 0) {
        CondorDrawUnitPanel(-40, 16);
        return 0;
    }
    CondorDrawPanel(6, g_CondorFingerX + 56, g_CondorFingerY + 16);
    CondorDrawUnitPanel(-40, 16);
    CondorSetPanelImage(11, 0xC0, g_CondorCmd0 * 16);
    CondorDrawPanel(11, 64, 16);
    CondorSetPanelClut(14, g_CondorPanelColor + 2);
    CondorDrawPanel(14, 56, 16);
    if (g_CondorCmdCount == 1) {
        return 0;
    }
    CondorSetPanelImage(12, 0xC0, g_CondorCmd1 * 16);
    CondorDrawPanel(12, 64, 32);
    CondorSetPanelClut(15, g_CondorPanelColor + 2);
    CondorDrawPanel(15, 56, 32);
    if (g_CondorCmdCount == 2) {
        return 0;
    }
    CondorSetPanelImage(13, 0xC0, g_CondorCmd2 * 16);
    CondorDrawPanel(13, 64, 48);
    CondorSetPanelClut(16, g_CondorPanelColor + 2);
    CondorDrawPanel(16, 56, 48);
    return 0;
}

static inline void CondorAddOffset(u_long* ot, CondorOffset* offset) {
    SetDrawOffset(&offset->prim, offset->pos);
    AddPrim(ot, &offset->prim);
}

// What is drawn from here on moves with the map.
static inline void CondorAddMapOffset(s32 depth, s32 slot, u16 x, u16 y) {
    x = -(g_CondorDrawnCamX + x);
    g_CondorDrawBuf->offsets[slot].pos[0] = x;
    g_CondorDrawBuf->offsets[slot].pos[1] = y - g_CondorDrawnCamY + g_CondorScreenY;
    CondorAddOffset(&g_CondorDrawBuf->ot[depth], &g_CondorDrawBuf->offsets[slot]);
}

// Draws one frame. The things on the map are drawn around the middle of the view.
// Both arms of the panels draw the HUD themselves: a shared call after them changes how the compiler joins the copies.
void CondorDrawScene(void) {
    CondorExplosion* explosion;
    POLY_FT4* poly;
    s16 i;

    g_CondorUnits[CONDOR_ARROW].pos.vx = g_CondorUnits[CONDOR_ARROW].view.vx = 0x400;
    g_CondorUnits[CONDOR_ARROW].angle.vx = 0;
    g_CondorUnits[CONDOR_ARROW].angle.vy = 0;
    g_CondorUnits[CONDOR_ARROW].angle.vz = 0;
    g_CondorUnits[CONDOR_PATH_MARK].pos.vx = g_CondorUnits[CONDOR_PATH_MARK].view.vx = 0x400;
    g_CondorUnits[CONDOR_PATH_MARK].angle.vx = 0;
    g_CondorUnits[CONDOR_PATH_MARK].angle.vy = 0;
    g_CondorUnits[CONDOR_PATH_MARK].angle.vz = 0;
    g_CondorUnits[CONDOR_LANDING_MARK].pos.vx = g_CondorUnits[CONDOR_LANDING_MARK].view.vx = 0x400;
    g_CondorUnits[CONDOR_LANDING_MARK].angle.vx = 0;
    g_CondorUnits[CONDOR_LANDING_MARK].angle.vy = 0;
    g_CondorUnits[CONDOR_LANDING_MARK].angle.vz = 0;
    if (g_CondorBufIdx == 0) {
        g_CondorScreenY = 0xF8;
    } else {
        g_CondorScreenY = 8;
    }

    g_CondorMenuPlace.x = g_CondorCursor.x;
    g_CondorMenuPlace.y = g_CondorCursor.y;
    if (g_CondorCursor.x - g_CondorCamX < 40) {
        g_CondorMenuPlace.x = g_CondorCamX + 40;
    }
    if (g_CondorMenuPlace.x - g_CondorCamX > 200) {
        g_CondorMenuPlace.x = g_CondorCamX + 200;
    }
    if (g_CondorCursor.y - g_CondorCamY >= 160) {
        g_CondorMenuPlace.y = g_CondorCursor.y - 112;
    }
    g_CondorMenuPlace.x = g_CondorCamX + 198;
    g_CondorMenuPlace.y = g_CondorCamY - 14;

    if (g_CondorWarningTimer >= 16) {
        g_CondorWarningTimer = -1;
    }
    g_CondorWarningTimer++;
    if (g_CondorMessageTimer != 0) {
        g_CondorMessageTimer--;
        CondorDrawPanel(10, CONDOR_STAY, CONDOR_STAY);
    }

    switch (g_CondorSubMode) {
    case CONDOR_MODE_DEFEAT:
        if (g_CondorBannerY == 64) {
            CondorDrawPointer(79);
        }
        CondorDrawBanner(g_CondorBannerY);
        break;
    case CONDOR_MODE_INTRO:
        if (g_CondorBattleState != CONDOR_BATTLE_PLACING) {
            CondorDrawBanner(g_CondorBannerY);
        }
        break;
    case CONDOR_MODE_VICTORY:
        CondorDrawBanner(g_CondorBannerY);
        break;
    }

    if (g_CondorSubMode == CONDOR_MODE_PAUSE) {
        if (g_CondorAnimTick & 0x20) {
            g_CondorPanels[44].x = g_CondorCamX + 0x88;
            g_CondorPanels[44].y = g_CondorCamY + 0x68;
            CondorDrawPanel(44, CONDOR_STAY, CONDOR_STAY);
        }
        CondorDrawHud();
    } else {
        CondorSetPanelImage(1, 0x20, 0x30);
        switch (g_CondorUiState) {
        case 0:
            break;
        case CONDOR_UI_MAP:
            if (g_CondorOutcome != 0 || g_CondorSubMode == CONDOR_MODE_CONFIRM ||
                g_CondorSubMode == CONDOR_MODE_PICTURE) {
                break;
            }
            if (g_CondorCurUnit != -1) {
                if (g_CondorUnits[g_CondorCurUnit].flags == 0 || g_CondorUnits[g_CondorCurUnit].deadTimer != 0) {
                    g_CondorCurUnit = -1;
                    break;
                }
                if (g_CondorNotice != 0) {
                    break;
                }
                if (g_CondorCurUnit >= CONDOR_ALLIES) {
                    g_CondorPanelColor = 1;
                } else {
                    g_CondorPanelColor = 0;
                }
                CondorDrawUnitPanel(-40, 16);
                CondorPlaceArrows();
            } else if (g_CondorSubMode == CONDOR_MODE_DUEL || g_CondorSubMode == CONDOR_MODE_DUEL_BACK) {
                CondorPlaceArrows();
            } else {
                if (g_CondorCanPlace == 0) {
                    g_CondorPanels[5].offset = &g_CondorCursor.x;
                    CondorDrawPanel(5, -4, -32);
                }
                CondorDrawPanel(1, -4, -32);
            }
            break;
        case CONDOR_UI_COMMANDS:
            if (g_CondorOutcome == 0) {
                if (g_CondorCurUnit >= CONDOR_ALLIES) {
                    g_CondorPanelColor = 1;
                } else {
                    g_CondorPanelColor = 0;
                }
                CondorPlaceArrows();
                CondorDrawCommands();
            }
            break;
        case CONDOR_UI_GOAL:
            if (g_CondorSubMode != CONDOR_MODE_CHOICE) {
                if (g_CondorCanPlace == 0) {
                    g_CondorPanels[5].offset = &g_CondorGoal.x;
                    CondorDrawPanel(5, -4, -32);
                }
                CondorSetPanelImage(9, 0x90, g_CondorOrderType * 16);
                CondorDrawPanel(9, 14, -32);
                CondorDrawPanel(46, -4, -32);
            } else if (g_CondorCurUnit != -1) {
                if (g_CondorCurUnit >= CONDOR_ALLIES) {
                    g_CondorPanelColor = 1;
                } else {
                    g_CondorPanelColor = 0;
                }
                CondorDrawUnitPanel(-40, 16);
                CondorPlaceArrows();
            }
            break;
        }
        CondorDrawHud();
    }
    CondorUpdatePopups();
    CondorDrawFlash();

    g_CondorDrawnCamX = g_CondorCamX;
    g_CondorDrawnCamY = g_CondorCamY;
    switch (g_CondorDebugMode) {
    case 0:
    case 1:
        CondorDrawMap(g_CondorDrawBuf->ot);
        break;
    case 3:
        CondorDrawMap(g_CondorDrawBuf->ot);
        // fall through
    case 2:
        CondorDrawNavDebug(&g_CondorDrawBuf->ot[0xFFE], g_CondorBufIdx);
        break;
    }
    CondorAddMapOffset(2, 4, -0x60, 0x188);
    CondorDrawUnits(g_CondorDrawBuf->ot, g_CondorBufIdx);
    g_CondorEffectDepth = 0;
    CondorDrawRing(g_CondorDrawBuf->ot, g_CondorBufIdx);
    g_CondorDrawBuf->offsets[0].pos[0] = 0;
    g_CondorDrawBuf->offsets[0].pos[1] = g_CondorScreenY;
    CondorAddOffset(&g_CondorDrawBuf->ot[0xFFF], &g_CondorDrawBuf->offsets[0]);
    CondorAddMapOffset(0xFFE, 1, -0x60, 0x188);
    CondorAddMapOffset(2, 2, -0x60, 0x188);
    g_CondorDrawBuf->offsets[3].pos[0] = 0;
    g_CondorDrawBuf->offsets[3].pos[1] = g_CondorScreenY;
    CondorAddOffset(&g_CondorDrawBuf->ot[0], &g_CondorDrawBuf->offsets[3]);
    g_CondorDrawBuf->offsets[5].pos[0] = 0;
    g_CondorDrawBuf->offsets[5].pos[1] = g_CondorScreenY - 8;
    CondorAddOffset(&g_CondorDrawBuf->ot[g_CondorEffectDepth + 32], &g_CondorDrawBuf->offsets[5]);
    explosion = g_CondorExplosions;
    poly = g_CondorDrawBuf->expPolys;
    for (i = 0; i < CONDOR_EXPLOSIONS; explosion++, i++, poly++) {
        if (explosion->step != 0xFF) {
            if (explosion->unitClass == CONDOR_CATAPULT) {
                CondorDrawSmoke(poly, explosion);
            } else {
                CondorDrawExplosion(poly, explosion);
            }
        }
    }
}

// The banner over the battle and its shadow.
void CondorDrawBanner(s16 end) {
    g_CondorBannerEnd = end;
    g_CondorPanels[17].x = g_CondorCamX + 0x20;
    g_CondorPanels[17].y = g_CondorCamY + g_CondorBannerY - 8;
    g_CondorPanels[18].x = g_CondorCamX + 0x20;
    g_CondorPanels[18].y = g_CondorCamY + g_CondorBannerY + 6;
    g_CondorPanels[18].w = 16;
    g_CondorPanels[17].w = 16;
    g_CondorPanels[17].h = 2;
    g_CondorPanels[18].h = 1;
    CondorSetPanelImage(17, 0, 0x88);
    CondorSetPanelImage(18, 0, 0xE0);
    CondorDrawPanel(18, CONDOR_STAY, CONDOR_STAY);
    CondorDrawPanel(17, CONDOR_STAY, CONDOR_STAY);
}

void CondorDrawScreenPanelY(s16 id, s16 y) {
    g_CondorPanels[id].y = g_CondorCamY + y;
    CondorDrawPanel(id, CONDOR_STAY, CONDOR_STAY);
}

// Draws a panel at a place of the screen, whatever part of the map it shows.
void CondorDrawScreenPanel(s16 id, s16 x, s16 y) {
    g_CondorPanels[id].x = g_CondorCamX + x;
    g_CondorPanels[id].y = g_CondorCamY + y;
    CondorDrawPanel(id, CONDOR_STAY, CONDOR_STAY);
}

#define CondorPutPanel(id, px, py) \
    g_CondorPanels[id].x = g_CondorCamX + (px); \
    g_CondorPanels[id].y = (py) + g_CondorCamY; \
    CondorDrawPanel(id, CONDOR_STAY, CONDOR_STAY)

// The two arrows, which take turns.
void CondorDrawPointer(s32 y) {
    if ((g_CondorAnimTick >> 4) & 1) {
        CondorSetPanelImage(21, 0xF0, 0xA8);
    } else {
        CondorSetPanelImage(21, 0xF0, 0xB8);
    }
    if ((g_CondorAnimTick >> 4) & 1) {
        CondorSetPanelImage(51, 0xE0, 0xB8);
    } else {
        CondorSetPanelImage(51, 0xE0, 0xA8);
    }
    CondorPutPanel(21, 0x88, y);
    CondorPutPanel(51, 0x98, y);
}

// One of the pieces between the ends of the gauge, when the gauge is that high.
static inline void CondorDrawGaugePart(s16 id, s16 height) {
    if (height >= 16) {
        CondorDrawScreenPanelY(id, 179 - height);
    }
}

// Puts the fighting fund, the gauge of how far the enemy has got, and the messages on the
// screen.
void CondorDrawHud(void) {
    s16 height;

    if (g_CondorBattleState != CONDOR_BATTLE_PLACING && g_CondorSubMode != CONDOR_MODE_PICTURE) {
        if (g_CondorEnemyAdvance >= 88 && g_CondorOutcome == 0 && g_CondorWarningTimer & 8) {
            if ((g_CondorWarningTimer & 7) == 0) {
                g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL1;
                g_CondorSoundParam1 = 0x40;
                g_CondorSoundParam2 = 0xDE;
                AkaoExec();
            }
            CondorPutPanel(30, 12, 83);
        }
        CondorPutPanel(27, 12, 80);
        CondorPutPanel(28, 16, 66);
        CondorPutPanel(29, 16, 181);

        g_CondorPanels[31].x = g_CondorCamX + 12;
        g_CondorPanels[32].x = g_CondorCamX + 12;
        g_CondorPanels[33].x = g_CondorCamX + 12;
        g_CondorPanels[34].x = g_CondorCamX + 12;
        g_CondorPanels[35].x = g_CondorCamX + 12;
        g_CondorPanels[36].x = g_CondorCamX + 12;
        height = g_CondorEnemyAdvance;
        if (height >= 16) {
            CondorSetPanelImage(31, 0x10, 0x20);
            CondorDrawScreenPanelY(31, 163);
            CondorSetPanelImage(36, 0x10, 0x10);
            CondorDrawScreenPanelY(36, 179 - height);
        } else {
            if (height >= 2) {
                CondorSetPanelImage(31, 0x10, 0x2F);
                CondorDrawScreenPanelY(31, 178);
            }
            CondorSetPanelImage(36, 0x10, height);
            CondorDrawScreenPanelY(36, 163);
        }
        height -= 16;
        CondorDrawGaugePart(32, height);
        CondorDrawGaugePart(33, height - 16);
        CondorDrawGaugePart(34, height - 32);
        CondorDrawGaugePart(35, height - 48);

        if (g_CondorSpeedStep >= 2) {
            CondorSetPanelClut(53, 0);
        } else {
            CondorSetPanelClut(53, 2);
        }
        if (g_CondorSpeedStep >= 3) {
            CondorSetPanelClut(54, 0);
        } else {
            CondorSetPanelClut(54, 2);
        }
        if (g_CondorSpeedStep >= 4) {
            CondorSetPanelClut(55, 0);
        } else {
            CondorSetPanelClut(55, 2);
        }
#ifndef CONDOR_WIDE_TEXT
        CondorDrawScreenPanel(56, 280, 136);
#endif
        CondorDrawScreenPanel(52, 288, 176);
        CondorDrawScreenPanel(53, 288, 168);
        CondorDrawScreenPanel(54, 288, 160);
        CondorDrawScreenPanel(55, 288, 152);
#ifdef CONDOR_WIDE_TEXT
        CondorDrawScreenPanel(56, 272, 136);
#ifdef RETAIL_PAL_DE
        CondorDrawScreenPanel(57, 272, 184);
#else
        CondorDrawScreenPanel(57, 288, 184);
#endif
#else
        CondorDrawScreenPanel(57, 280, 184);
#endif
    }

    if (g_CondorNotice != 0) {
        if (g_CondorPauseFlag == 0) {
            g_CondorPauseFlag++;
            CondorDarkenMap();
        }
        if (g_CondorSubMode != CONDOR_MODE_NOTICE) {
            CondorDrawPointer(63);
        }
        g_CondorPanels[19].x = g_CondorCamX + 32;
        g_CondorPanels[19].y = g_CondorCamY + g_CondorBannerY - 24;
        g_CondorPanels[20].x = g_CondorCamX + 32;
        g_CondorPanels[20].y = g_CondorCamY + g_CondorBannerY - 21;
        CondorDrawPanel(20, CONDOR_STAY, CONDOR_STAY);
        CondorDrawPanel(19, CONDOR_STAY, CONDOR_STAY);
        CondorDrawBanner(48);
        g_CondorIntroStep++;
        if (g_CondorIntroStep >= 480) {
            CondorStartPhase(CONDOR_LIGHT_FULL);
            g_CondorNotice = 0;
            g_CondorPauseFlag = 0;
            CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
        }
    }

    if (g_CondorSubMode == CONDOR_MODE_RING) {
        g_CondorPanels[17].x = g_CondorCamX + 104;
        g_CondorPanels[17].y = g_CondorCamY + 16;
        g_CondorPanels[17].w = 7;
        g_CondorPanels[17].h = 2;
        g_CondorPanels[18].x = g_CondorCamX + 136;
        g_CondorPanels[18].y = g_CondorCamY + 21;
        g_CondorPanels[18].w = 5;
        g_CondorPanels[18].h = 2;
        CondorSetPanelImage(17, 0, 0xC8);
        CondorSetPanelImage(18, 0x80, 0xC0);
        CondorDrawPanel(18, CONDOR_STAY, CONDOR_STAY);
        CondorDrawPanel(17, CONDOR_STAY, CONDOR_STAY);
        CondorPutPanel(20, 64, 141);
        g_CondorPanels[39].x = g_CondorCamX - g_CondorHpTextX + 132;
        g_CondorPanels[39].y = g_CondorCamY + 159;
        CondorDrawPanel(39, CONDOR_STAY, CONDOR_STAY);
        g_CondorPanels[40].x = g_CondorCamX - g_CondorAttackTextX + 136;
        g_CondorPanels[40].y = g_CondorCamY + 172;
        CondorDrawPanel(40, CONDOR_STAY, CONDOR_STAY);
        CondorPutPanel(41, 132, 185);
        CondorPutPanel(48, 166, 170);
        CondorPutPanel(37, 64, 136);
        CondorPutPanel(38, 64, 168);
        height = (g_CondorAnimTick >> 3) & 3;
        if (height == 3) {
            height = 1;
        }
        CondorSetPanelImage(58, 0x60, height * 32 + 16);
        CondorPutPanel(58, 144, 100);
        return;
    }

    if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
        if (g_CondorSubMode == CONDOR_MODE_CONFIRM) {
            g_CondorPanels[6].offset = NULL;
            CondorDrawPanel(6, CONDOR_STAY, CONDOR_STAY);
            g_CondorPanels[6].offset = &g_CondorMenuPlace.x;
            g_CondorPanels[42].x = g_CondorCamX + 56;
            g_CondorPanels[42].y = g_CondorCamY + 75;
            g_CondorPanels[43].x = g_CondorCamX + 64;
            g_CondorPanels[43].y = g_CondorCamY + 89;
            CondorDrawPanel(42, CONDOR_STAY, CONDOR_STAY);
            CondorDrawPanel(43, CONDOR_STAY, CONDOR_STAY);
            g_CondorPanels[49].x = g_CondorCamX + 28;
            g_CondorPanels[49].y = g_CondorCamY + 64;
            g_CondorPanels[49].offset = NULL;
            CondorDrawPanel(49, CONDOR_STAY, CONDOR_STAY);
            CondorDrawBanner(48);
            g_CondorBannerY = g_CondorBannerEnd;
        } else {
            CondorDrawPointer(192);
            if (g_CondorSpawnPending == 0 || g_CondorSubMode != CONDOR_MODE_RING) {
                CondorDrawBanner(176);
                g_CondorBannerY = g_CondorBannerEnd;
            }
        }
    }
}

// Sets up all the pictures of the screen. The ones with a pointer move along with that place.
void CondorInitPanels(void) {
    s32 i;

    g_CondorCursor.x = g_CondorCamX + 0x98;
    g_CondorCursor.y = g_CondorCamY + 0x60;
    CondorInitPanel(1, 2, 2, 0, 0x30, 0, 0, 0x3C0, 0, 0x3C0, 0xF6, &g_CondorCursor.x);
    CondorInitPanel(2, 6, 1, 0xA0, 0, 0, 0, 0x380, 0, 0x380, 0xF7, &g_CondorMenuPlace.x);
    CondorInitPanel(3, 6, 1, 0, 0xD0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(4, 6, 3, 0, 0, 0, 1, 0x380, 0, 0x380, 0xF2, &g_CondorMenuPlace.x);
    CondorInitPanel(5, 2, 2, 0x40, 0x30, 0, 0, 0x3C0, 0, 0x3C0, 0xF6, &g_CondorCursor.x);
    CondorInitPanel(6, 1, 1, 0xD0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(7, 1, 1, 0, 0x30, 0, 0, 0x3C0, 0, 0x3C0, 0xF6, &g_CondorGoal.x);
#ifdef CONDOR_WIDE_TEXT
    CondorInitPanel(9, 3, 1, 0xA0, 8, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, &g_CondorGoal.x);
#else
    CondorInitPanel(9, 2, 1, 0xA0, 8, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, &g_CondorGoal.x);
#endif
    CondorInitPanel(10, 1, 2, 0x20, 0x50, 0, 0, 0x3C0, 0, 0x3C0, 0xF6, &g_CondorGoal.x);
    CondorInitPanel(11, 3, 1, 0, 0, 0, 0, 0x3C0, 0, 0x3C0, 0xF7, &g_CondorMenuPlace.x);
    CondorInitPanel(12, 3, 1, 0, 0, 0, 0, 0x3C0, 0, 0x3C0, 0xF7, &g_CondorMenuPlace.x);
    CondorInitPanel(13, 3, 1, 0, 0, 0, 0, 0x3C0, 0, 0x3C0, 0xF7, &g_CondorMenuPlace.x);
    CondorInitPanel(14, 4, 1, 0x60, 0, 0, 1, 0x380, 0, 0x380, 0xF2, &g_CondorMenuPlace.x);
    CondorInitPanel(15, 4, 1, 0x60, 0, 0, 1, 0x380, 0, 0x380, 0xF2, &g_CondorMenuPlace.x);
    CondorInitPanel(16, 4, 1, 0x60, 0, 0, 1, 0x380, 0, 0x380, 0xF2, &g_CondorMenuPlace.x);
    CondorInitPanel(17, 16, 2, 0, 0x88, 0, 1, 0x380, 0, 0x380, 0xF2, NULL);
    CondorInitPanel(18, 16, 1, 0, 0xE0, 0, 0, 0x3C0, 0, 0x3C0, 0xF7, NULL);
    CondorInitPanel(19, 8, 2, 0, 0x70, 0, 1, 0x380, 0, 0x380, 0xF2, NULL);
    CondorInitPanel(20, 6, 1, 0xA0, 0, 0, 0, 0x380, 0, 0x380, 0xF7, NULL);
    CondorInitPanel(21, 1, 1, 0xF0, 0x70, 0, 0, 0x380, 0, 0x380, 0xF5, NULL);
    CondorInitPanel(22, 1, 1, 0x80, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(23, 1, 1, 0x90, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(24, 1, 1, 0xA0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(25, 1, 1, 0xB0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(26, 1, 1, 0xC0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, &g_CondorMenuPlace.x);
    CondorInitPanel(27, 1, 7, 0, 0x10, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(28, 2, 1, 0x20, 0x10, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(29, 2, 1, 0x20, 0x20, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
#ifdef CONDOR_WIDE_TEXT
    CondorInitPanel(30, 4, 1, 0x20, 0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
#else
    CondorInitPanel(30, 3, 1, 0x20, 0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
#endif
    CondorInitPanel(31, 1, 1, 0x10, 0x20, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(32, 1, 1, 0x10, 0x18, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(33, 1, 1, 0x10, 0x18, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(34, 1, 1, 0x10, 0x18, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(35, 1, 1, 0x10, 0x18, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(36, 1, 1, 0x10, 0x10, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(37, 6, 2, 0, 0xA8, 0, 1, 0x380, 0, 0x380, 0xF2, NULL);
    CondorInitPanel(38, 6, 2, 0x60, 0xA8, 0, 1, 0x380, 0, 0x380, 0xF2, NULL);
    CondorInitPanel(39, 2, 1, 0x60, 0xC0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(40, 2, 1, 0x60, 0xD0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(41, 2, 1, 0x60, 0xE0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
#ifdef CONDOR_WIDE_TEXT
    CondorInitPanel(42, 3, 1, 0xA0, 0x10, 0, 0, 0x380, 0, 0x380, 0xF7, NULL);
    CondorInitPanel(43, 3, 1, 0xD0, 0x10, 0, 0, 0x380, 0, 0x380, 0xF7, NULL);
#else
    CondorInitPanel(42, 3, 1, 0xA0, 0, 0, 0, 0x380, 0, 0x380, 0xF7, NULL);
    CondorInitPanel(43, 3, 1, 0xD0, 0, 0, 0, 0x380, 0, 0x380, 0xF7, NULL);
#endif
    CondorInitPanel(44, 3, 1, 0, 0x80, 0, 0, 0x3C0, 0, 0x3C0, 0xF7, NULL);
    CondorInitPanel(45, 4, 2, 0, 0x90, 0, 1, 0x3C0, 0, 0x3C0, 0x1F2, NULL);
    CondorInitPanel(46, 2, 2, 0x20, 0x50, 0, 0, 0x3C0, 0, 0x3C0, 0xF6, &g_CondorGoal.x);
    CondorInitPanel(47, 6, 4, 0, 0x30, 0, 1, 0x380, 0, 0x380, 0xF2, NULL);
    CondorInitPanel(48, 5, 2, 0, 0xC0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    CondorInitPanel(49, 6, 3, 0x60, 0x40, 0, 1, 0x380, 0, 0x380, 0xF2, NULL);
    CondorInitPanel(50, 1, 1, 0, 0xE0, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
    CondorInitPanel(51, 1, 1, 0xE0, 0x70, 0, 0, 0x380, 0, 0x380, 0xF5, NULL);
    CondorInitPanel(52, 1, 1, 0xF0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
    CondorInitPanel(53, 1, 1, 0xF0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
    CondorInitPanel(54, 1, 1, 0xF0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
    CondorInitPanel(55, 1, 1, 0xF0, 0x78, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
#ifdef CONDOR_WIDE_TEXT
    CondorInitPanel(56, 3, 1, 0xD0, 0x50, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
#else
    CondorInitPanel(56, 2, 1, 0xE0, 0x50, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
#endif
#ifdef RETAIL_PAL_DE
    CondorInitPanel(57, 3, 1, 0xD0, 0x60, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
#else
    CondorInitPanel(57, 2, 1, 0xE0, 0x60, 0, 0, 0x380, 0, 0x380, 0xF0, NULL);
#endif
    CondorInitPanel(58, 2, 2, 0x60, 0x10, 0, 0, 0x3C0, 0, 0x3C0, 0xF6, NULL);
    for (i = 0; i < 16; i++) {
        CondorInitPanel(i + 59, 1, 1, i * 16, 0xB0, 0, 0, 0x3C0, 0, 0x3C0, 0xF0, NULL);
    }
}

// The triangle under the current unit is shown to the programmers.
void CondorUpdateDebugTri(void) {
    if (g_CondorUiState > 0 && g_CondorCurUnit != -1) {
        g_CondorDebugTriIdx = g_CondorUnits[g_CondorCurUnit].navTri;
    } else {
        g_CondorDebugTriIdx = -1;
    }
}
