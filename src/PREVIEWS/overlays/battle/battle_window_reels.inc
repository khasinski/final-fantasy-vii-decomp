// The reels of Cait Sith, of Tifa and of the Battle Square, the same in both files battle_window.c. Before the include
// they define WINDOW_LOCAL, DRAW_HANDICAP_POINTS_TITLE, HANDICAP_START_TEXT, HANDICAP_INTRO_TEXT and HANDICAP_NAMES.

void BattleCaitSithSlotsReset(void) {
    s32 i;

    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        g_BattleReelStopped[i] = 0;
    }
    g_BattleReelInputDelay = 10;
    g_BattleReelsStoppedCount = 0;
    g_BattleReelSpeed = 2;
}

s32 BattleCaitSithSlotsGetState(void) {
    if (!g_BattleReelStopped[0]) {
        return REELS_SPINNING;
    }
    if (g_BattleReelsStoppedCount == NUM_CAIT_SITH_REELS) {
        return REELS_STOPPED;
    }
    return REELS_STOPPING;
}

// The first reel stops where the button is pressed. Depending on what it shows and on chance the other two
// may then slip on for up to four symbols until they show the same.
void BattleMenuDrawCaitSithSlots(void) {
    s32 i;
    s32 j;
    s32 texX;
    s32 texY;
    s32 top;
    s32 scrollY;
    s32 clutY;
    s32 frames;
    s32 x;
    u8 u;
    u8 v;

    x = 108;
    SysMenuDrawReelShade(x, 3, NUM_CAIT_SITH_REELS * 32, 50);
    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        if (!g_BattleReelStopped[i]) {
            g_BattleReelPositions[i]++;
        } else if (g_BattleReelPositions[i] & (g_BattleReelFramesPerSymbol[g_BattleReelSpeed] - 1)) {
            g_BattleReelPositions[i]++;
        } else {
            switch (i) {
            case 1:
                if (g_CaitSithReelsRigged && g_CaitSithReelResults[0] != g_CaitSithReelResults[1] &&
                    g_CaitSithReelNudges[0] != 0) {
                    g_CaitSithReelNudges[0]--;
                    g_BattleReelPositions[1]++;
                }
                break;
            case 2:
                if (g_CaitSithReelsRigged) {
                    if (g_CaitSithReelResults[1] != g_CaitSithReelResults[2] && g_CaitSithReelNudges[1] != 0) {
                        g_CaitSithReelNudges[1]--;
                        g_BattleReelPositions[2]++;
                    }
                } else if (g_CaitSithReelResults[0] == g_CaitSithReelResults[1] &&
                           g_CaitSithReelResults[0] == g_CaitSithReelResults[2]) {
                    g_BattleReelPositions[2]++;
                }
                break;
            }
        }
    }
    switch (g_BattleMenuLimitSlot) {
    case 0:
        texX = 320;
        texY = 0;
        break;
    case 1:
        texX = 320;
        texY = 256;
        break;
    case 2:
        texX = 384;
        texY = 256;
        break;
    }
    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        frames = g_BattleReelFramesPerSymbol[g_BattleReelSpeed];
        x = i * 32 + 108;
        top = (g_BattleReelPositions[i] >> (g_BattleReelSpeed + 1)) & 0xF;
        scrollY = (48 / frames) * (g_BattleReelPositions[i] & (frames - 1));
        for (j = 0; j < 3; j++) {
            u = g_CaitSithSymbolUVs[i][g_CaitSithReels[i][(j - top) & 0xF]].u;
            v = g_CaitSithSymbolUVs[i][g_CaitSithReels[i][(j - top) & 0xF]].v;
            SetPolyFT4(g_PolyPtr.ft4);
            SetShadeTex(g_PolyPtr.ft4, 1);
            g_PolyPtr.ft4->x0 = x;
            g_PolyPtr.ft4->y0 = scrollY + j * 48 - 44;
            g_PolyPtr.ft4->x1 = x + 32;
            g_PolyPtr.ft4->y1 = scrollY + j * 48 - 44;
            g_PolyPtr.ft4->x2 = x;
            g_PolyPtr.ft4->y2 = scrollY + j * 48 + 4;
            g_PolyPtr.ft4->x3 = x + 32;
            g_PolyPtr.ft4->y3 = scrollY + j * 48 + 4;
            g_PolyPtr.ft4->u0 = u;
            g_PolyPtr.ft4->v0 = v;
            g_PolyPtr.ft4->u1 = u + 32;
            g_PolyPtr.ft4->v1 = v;
            g_PolyPtr.ft4->u2 = u;
            g_PolyPtr.ft4->v2 = v + 48;
            g_PolyPtr.ft4->u3 = u + 32;
            g_PolyPtr.ft4->v3 = v + 48;
            clutY = 482;
            if (g_CaitSithReels[i][(j - top) & 0xF] == 0) {
                clutY = 481;
            }
            g_PolyPtr.ft4->clut = GetClut(16, clutY);
            g_PolyPtr.ft4->tpage = GetTPage(0, 2, texX, texY);
            AddPrim(g_CurrentOT, g_PolyPtr.ft4);
            g_PolyPtr.ft4++;
        }
    }
    if (g_BattleReelInputDelay != 0) {
        g_BattleReelInputDelay--;
    }
    if ((g_Pad0KeysPressed & PAD_CIRCLE) && g_BattleReelInputDelay == 0 && !g_SavemapBusy) {
        switch (g_BattleReelsStoppedCount) {
        case 1:
            if (g_CaitSithReelsRigged) {
                g_CaitSithReelNudges[0] = 4;
            }
            break;
        case 2:
            if (g_CaitSithReelsRigged) {
                g_CaitSithReelNudges[1] = 4;
            }
            break;
        }
        if (g_BattleReelsStoppedCount == 0) {
            g_CaitSithReelsRigged = 0;
            switch (g_CaitSithReelResults[0]) {
            case 0:
                if (!(Savemap.time & 0x3F)) {
                    g_CaitSithReelsRigged = 1;
                }
                break;
            case 1:
            case 5:
                if (!(Savemap.time & 1)) {
                    g_CaitSithReelsRigged = 1;
                }
                break;
            case 3:
                if (!(Savemap.time & 3)) {
                    g_CaitSithReelsRigged = 1;
                }
                break;
            case 2:
            case 4:
                g_CaitSithReelsRigged = 1;
                break;
            }
        }
        g_BattleReelStopped[g_BattleReelsStoppedCount] = 1;
        if (g_BattleReelsStoppedCount < NUM_CAIT_SITH_REELS + 1) {
            if (g_BattleReelsStoppedCount == NUM_CAIT_SITH_REELS - 1) {
                BattlePlaySoundSlot3(SOUND_REEL_STOP);
            }
            g_BattleReelsStoppedCount++;
        }
    }
    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        top = g_BattleReelPositions[i] & (g_BattleReelFramesPerSymbol[g_BattleReelSpeed] - 1);
        top = ((g_BattleReelPositions[i] >> (g_BattleReelSpeed + 1)) & 0xF) + (top != 0);
        g_CaitSithReelResults[i] = g_CaitSithReels[i][(1 - top) & 0xF];
    }
    BattleMenuSetListClip(WIDGET_CAIT_SITH_SLOTS);
}

void BattleCaitSithSlotsStoreResult(void) {
    s32 i;
    s32 symbol;

    for (i = 0; i < NUM_CAIT_SITH_REELS; i++) {
        symbol = (1 - ((g_BattleReelPositions[i] >> (g_BattleReelSpeed + 1)) & 0xF)) & 0xF;
        g_BattleData.caitSithRolls[i] = g_CaitSithReels[i][symbol];
    }
}

// One reel for every Limit that has been learned
void BattleTifaSlotsReset(void) {
    s32 i;
    s32 limitCount;

    for (i = 0; i < NUM_TIFA_REELS; i++) {
        g_BattleReelStopped[i] = 0;
    }
    g_BattleReelInputDelay = 10;
    g_BattleReelSpeed = 2;
    g_BattleReelsStoppedCount = 0;
    switch (Savemap.party[CHAR_TIFA].limit_level) {
    case 1:
        limitCount = 3;
        break;
    case 2:
        limitCount = 6;
        break;
    case 3:
        limitCount = 9;
        break;
    case 4:
        limitCount = 10;
        break;
    }
    g_TifaReelCount = 0;
    for (i = 0; i < limitCount; i++) {
        if ((Savemap.party[CHAR_TIFA].limit_learn >> i) & 1) {
            g_TifaReelIds[g_TifaReelCount] = i;
            g_TifaReelCount++;
        }
    }
}

s32 BattleTifaSlotsGetState(void) {
    if (!g_BattleReelStopped[0]) {
        return REELS_SPINNING;
    }
    if (g_BattleReelsStoppedCount == g_TifaReelCount) {
        return REELS_STOPPED;
    }
    return REELS_STOPPING;
}

void BattleMenuDrawTifaSlots(void) {
    s32 i;
    s32 j;
    s32 left;
    s16 u;

    left = 160 - g_TifaReelCount * 16;
    SysMenuDrawReelShade(left, 3, g_TifaReelCount * 32, 50);
    for (i = 0; i < g_TifaReelCount; i++) {
        for (j = 0; j < 5; j++) {
            switch (g_TifaReels[g_TifaReelIds[i]][(j - g_BattleReelPositions[i] / 4) & 0xF]) {
            case TIFA_REEL_YEAH:
                u = 160;
                break;
            case TIFA_REEL_HIT:
                u = 192;
                break;
            case TIFA_REEL_MISS:
                u = 224;
                break;
            }
            SysMenuDrawTexturedRect(left + i * 32, j * 16 + (s16)((g_BattleReelPositions[i] & 3) * 4 - 12), u, 64, 32,
                                    16, 11, 0);
        }
    }
    SysMenuSetDrawMode(0, 1, 0x5F, NULL);
    BattleMenuSetListClip(WIDGET_TIFA_SLOTS);
    // a stopped reel goes on to the next whole symbol
    for (i = 0; i < g_TifaReelCount; i++) {
        if (!g_BattleReelStopped[i]) {
            g_BattleReelPositions[i]++;
        } else if (g_BattleReelPositions[i] & 3) {
            g_BattleReelPositions[i]++;
        }
    }
    if (g_BattleReelInputDelay != 0) {
        g_BattleReelInputDelay--;
    }
    if ((g_Pad0KeysPressed & PAD_CIRCLE) && g_BattleReelInputDelay == 0 && !g_SavemapBusy) {
        g_BattleReelStopped[g_BattleReelsStoppedCount] = 1;
        if (g_BattleReelsStoppedCount < g_TifaReelCount) {
            if (++g_BattleReelsStoppedCount == g_TifaReelCount) {
                BattlePlaySoundSlot3(SOUND_REEL_STOP);
            }
        }
    }
}

void BattleTifaSlotsStoreResult(void) {
    s32 i;

    for (i = 0; i < g_TifaReelCount; i++) {
        g_BattleData.tifaReels[i] = g_TifaReels[g_TifaReelIds[i]][(2 - g_BattleReelPositions[i] / 4) & 0xF];
    }
}

void BattleHandicapResetInput(void) {
    g_HandicapInputFlag = 0;
    g_BattleReelInputDelay = 10;
}

// The reels to choose from are in the file loaded to the battle buffer: by seed, reel and round.
void BattleHandicapLoadReel(void) {
    s32* reels = (s32*)BATTLE_UNPACK_BUFFER;
    s32 i;

    for (i = 0; i < 3; i++) {
        g_HandicapReels[g_HandicapRound * 3 + i] = reels[g_HandicapReelSeed * 21 + i * 7 + g_HandicapRound];
    }
}

s32 BattleHandicapIsReelStopped(void) { return g_HandicapReelStopped[g_HandicapRound]; }

WINDOW_LOCAL s32 BattleAbsS32(s32 value) { return value < 0 ? -value : value; }

// Symbol of a handicap reel, `row` symbols below the top of the window
#define HANDICAP_SYMBOL(round, row)                                                                                    \
    g_HandicapReels[(round) * 3 + BattleAbsS32(((row) - g_HandicapReelPositions[round] / 8) % 3)]

void BattleMenuDrawHandicap(void) {
    RECT texWindow;
    s32 i;
    s32 j;
    s32 reelCount;
    s32 left;
    s32 symbol;
    s32 points;
    s32 y;
    s32 scrollY;
    s32 u;
    s32 v;
    s32 top;
    s32 halfWidth;
    u8* text;

    switch (g_HandicapState) {
    case HANDICAP_STATE_MENU:
        Savemap.memory_bank_1[BANK1_ARENA_ROUND] = g_HandicapRound + 1;
        SysMenuDrawString(16, 8, g_HandicapTitleText, 7);
        SysMenuDrawString(46, 28, g_HandicapOptionsText, 7);
        points = Savemap.memory_bank_1[BANK1_BATTLE_POINTS] + (Savemap.memory_bank_1[BANK1_BATTLE_POINTS + 1] << 8) +
                 (Savemap.memory_bank_1[BANK1_BATTLE_POINTS + 2] << 16) +
                 (Savemap.memory_bank_1[BANK1_BATTLE_POINTS + 3] << 24);
        DRAW_HANDICAP_POINTS_TITLE();
        SysMenuDrawDigitsWithoutLeadingZeroes(240, 28, points, 10, 7);
        break;
    case HANDICAP_STATE_SPIN:
        // the reels of the earlier rounds stay in view
        reelCount = g_HandicapRound + 1;
        left = 160 - reelCount * 16;
        SysMenuDrawReelShade(left, 3, reelCount * 32, 50);
        for (i = 0; i < reelCount; i++) {
            for (j = 0; j < 4; j++) {
                top = g_HandicapReelPositions[i] / 8 + 1;
                symbol = HANDICAP_ID(g_HandicapReels[i * 3 + BattleAbsS32((j - top) % 3)]);
                y = j * 32;
                u = symbol % 5;
                v = symbol / 5;
                u *= 32;
                v *= 32;
                scrollY = (g_HandicapReelPositions[i] & 7) * 4 - 52;
                y += scrollY;
                SetSprt(g_PolyPtr.sprt);
                SetShadeTex(g_PolyPtr.sprt, 1);
                g_PolyPtr.sprt->x0 = left + i * 32;
                g_PolyPtr.sprt->y0 = y;
                g_PolyPtr.sprt->u0 = u;
                g_PolyPtr.sprt->v0 = v;
                g_PolyPtr.sprt->w = 32;
                g_PolyPtr.sprt->h = 32;
                g_PolyPtr.sprt->clut = GetClut(288, g_HandicapSymbolCluts[symbol] + MENU_CLUT_Y);
                AddPrim(g_CurrentOT, g_PolyPtr.sprt++);
            }
        }
        setRECT(&texWindow, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, 0x58, texWindow); // BUG: passed by value
        BattleMenuSetListClip(WIDGET_HANDICAP);
        for (i = 0; i < reelCount; i++) {
            if (!g_HandicapReelStopped[i]) {
                g_HandicapReelPositions[i]++;
            } else if (g_HandicapReelPositions[i] & 7) {
                g_HandicapReelPositions[i]++;
            }
        }
        if (g_BattleReelInputDelay != 0) {
            g_BattleReelInputDelay--;
        }
        if ((g_Pad0KeysPressed & PAD_CIRCLE) && g_BattleReelInputDelay == 0 && !g_SavemapBusy) {
            g_HandicapReelStopped[g_HandicapRound] = 1;
            BattlePlaySoundSlot3(SOUND_REEL_STOP);
        }
        break;
    case HANDICAP_STATE_START:
        text = HANDICAP_START_TEXT;
        halfWidth = SysGetSingleStringWidth(text) / 2;
        SysMenuDrawString(160 - halfWidth, 22, text, g_BattleMenuFrameCount & 7);
        break;
    case HANDICAP_STATE_RESULT:
        SysMenuDrawString(137, 28, HANDICAP_NAMES[0], 7);
        SysMenuDrawString(85, 12, HANDICAP_NAMES[HANDICAP_ID(HANDICAP_SYMBOL(g_HandicapRound, 1)) + 1],
                          g_BattleMenuFrameCount & 7);
        break;
    case HANDICAP_STATE_INTRO:
        text = HANDICAP_INTRO_TEXT;
        halfWidth = SysGetSingleStringWidth(text) / 2;
        SysMenuDrawString(160 - halfWidth, 12, text, g_BattleMenuFrameCount & 7);
        break;
    case HANDICAP_STATE_DONE:
        break;
    }
}

// BUG: no value with an empty party
WINDOW_LOCAL s32 BattleMenuGetLastActivePartyId(void) {
    s32 i;
    s32 id;

    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            id = Savemap.partyID[i];
        }
    }
    return id;
}

// BUG: no value with an empty party
WINDOW_LOCAL s32 BattleMenuGetLastActivePartyIndex(void) {
    s32 i;
    s32 slot;

    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            slot = i;
        }
    }
    return slot;
}

WINDOW_LOCAL s32 BattleMenuIsMateriaColorBanned(u32 handicap, s32 color) {
    s32 banned = 0;

    switch (handicap) {
    case HANDICAP_NO_MAGIC_MATERIA:
        if (color == MATERIA_COLOR_MAGIC) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_SUMMON_MATERIA:
        if (color == MATERIA_COLOR_SUMMON) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_SUPPORT_MATERIA:
        if (color == MATERIA_COLOR_SUPPORT) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_INDEPENDENT_MATERIA:
        if (color == MATERIA_COLOR_INDEPENDENT) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_COMMAND_MATERIA:
        if (color == MATERIA_COLOR_COMMAND) {
            banned = 1;
        }
        break;
    case HANDICAP_NO_MATERIA:
        banned = 1;
        break;
    }
    return banned;
}

WINDOW_LOCAL void BattleMenuStripRestrictedMateria(s32 charId, s32 handicap) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (Savemap.party[charId].materia_weapon[i] != -1 &&
            BattleMenuIsMateriaColorBanned(handicap,
                                           SysMenuGetMateriaColorByType(Savemap.party[charId].materia_weapon[i]))) {
            Savemap.party[charId].materia_weapon[i] = -1;
        }
        if (Savemap.party[charId].materia_armor[i] != -1 &&
            BattleMenuIsMateriaColorBanned(handicap,
                                           SysMenuGetMateriaColorByType(Savemap.party[charId].materia_armor[i]))) {
            Savemap.party[charId].materia_armor[i] = -1;
        }
    }
}

// Called before the next fight: adds the points of the last reel and applies its handicap, to the savemap where
// it can. The ones that change values derived from the equipment are applied again for every round so far.
void BattleHandicapApply(void) {
    u8* const savedPoints = &Savemap.memory_bank_1[BANK1_BATTLE_POINTS];
    s32 round;
    s32 points;
    s32 handicap;
    s32 charId;
    s32 slot;
    s32 i;

    round = g_HandicapRound - 1;
    points = savedPoints[0] + (savedPoints[1] << 8) + (savedPoints[2] << 16) + (savedPoints[3] << 24);
    points += HANDICAP_POINTS(HANDICAP_SYMBOL(round, 1));
    savedPoints[0] = points;
    savedPoints[1] = points >> 8;
    savedPoints[2] = points >> 16;
    savedPoints[3] = points >> 24;
    handicap = HANDICAP_ID(HANDICAP_SYMBOL(round, 1));
    charId = BattleMenuGetLastActivePartyId();
    slot = BattleMenuGetLastActivePartyIndex();
    g_BattleStartFXFlags = 0;
    switch (handicap) {
    case HANDICAP_NO_MAGIC_MATERIA:
    case HANDICAP_NO_SUMMON_MATERIA:
    case HANDICAP_NO_SUPPORT_MATERIA:
    case HANDICAP_NO_INDEPENDENT_MATERIA:
    case HANDICAP_NO_COMMAND_MATERIA:
    case HANDICAP_NO_MATERIA:
        BattleMenuStripRestrictedMateria(charId, handicap);
        g_BattleMenuTables[slot].command.column = 0;
        g_BattleMenuTables[slot].command.row = 0;
        break;
    case HANDICAP_NO_ACCESSORY:
        Savemap.party[charId].accessory = 0xFF;
        break;
    case HANDICAP_HALF_DEXTERITY:
        Savemap.party[charId].dexterity >>= 1;
        break;
    case HANDICAP_TIME_DAMAGE:
        Savemap.party[charId].curHP -= SysGetHoursFromSeconds(Savemap.time) * 30;
        break;
    case HANDICAP_LEVEL_DOWN_5:
        Savemap.party[charId].level -= 5;
        break;
    case HANDICAP_LEVEL_DOWN_10:
        Savemap.party[charId].level -= 10;
        break;
    case HANDICAP_HALF_HP:
        Savemap.party[charId].hp_base >>= 1;
        break;
    case HANDICAP_HALF_MP:
        Savemap.party[charId].mp_base >>= 1;
        break;
    case HANDICAP_HALF_HP_MP:
        Savemap.party[charId].hp_base >>= 1;
        Savemap.party[charId].mp_base >>= 1;
        break;
    case HANDICAP_ZERO_MP:
        Savemap.party[charId].curMP = 0;
        break;
    case HANDICAP_HP_RESTORED:
        g_BattleStartFXFlags |= START_FX_RESTORE_HP;
        break;
    case HANDICAP_SMALL:
        g_BattleStartFXFlags |= START_FX_SMALL;
        break;
    case HANDICAP_POISON:
        g_BattleStartFXFlags |= START_FX_POISON;
        break;
    case HANDICAP_FROG:
        g_BattleStartFXFlags |= START_FX_FROG;
        break;
    }
    if (Savemap.party[charId].level > 100 || Savemap.party[charId].level == 0) {
        Savemap.party[charId].level = 1;
    }
    if (Savemap.party[charId].curHP > 9999 || Savemap.party[charId].curHP == 0) {
        Savemap.party[charId].curHP = 1;
    }
    SysInitPlayerStatFromEquip(slot);
    SysInitPlayerStatFromMateria((u8)slot);
    for (i = 0; i < g_HandicapRound; i++) {
        handicap = HANDICAP_ID(HANDICAP_SYMBOL(i, 1));
        switch (handicap) {
        case HANDICAP_ATTACK_ONLY:
            g_BattleStartFXFlags |= START_FX_ATTACK_ONLY;
            break;
        case HANDICAP_HALF_DEFENCE:
            g_ActiveCharacters[slot].physDefence >>= 1;
            break;
        case HANDICAP_HALF_ATTACK:
            g_ActiveCharacters[slot].physAttack >>= 1;
            break;
        case HANDICAP_HALF_ATTACK_PERCENT:
            g_ActiveCharacters[slot].weapon.attackPercent >>= 1;
            break;
        }
    }
    g_BattleShownHp[slot] = g_ActiveCharacters[slot].hp << 8;
    g_BattleShownMp[slot] = g_ActiveCharacters[slot].mp << 8;
    g_BattleMenuTables[slot].command.column = 0;
    g_BattleMenuTables[slot].command.row = 0;
}
