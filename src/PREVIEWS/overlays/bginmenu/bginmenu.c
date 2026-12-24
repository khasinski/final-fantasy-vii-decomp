//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"

// 16-bit value at any byte of a field script memory bank.
typedef struct {
    u8 lo;
    u8 hi;
} BankU16;

s32 g_BginMenuState = -1; // index of the active table
MenuRect g_BginWindows[2] = {
    {0, 5, 364, 24},
    {0, 29, 364, 195},
};
u8 g_BginUnderConstruction[8] = _S("こうじちゅう"); // "under construction"
s32 g_BginStateOrder[8] = {4, 3, 2, 1, -1, -1, -1, -1};
u8 g_MagicMateriaIds[21] = {
    49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 64, 65, 68, 69, 70, 71, 72,
};
u8 g_SummonMateriaIds[16] = {74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89};
u8 g_CommandMateriaIds[7] = {36, 37, 39, 40, 41, 42, 43};
u8 g_BahamutMateriaIds[2] = {81, 85}; // Bahamut and Neo Bahamut
MenuTable g_BginMenuTables[3];

void BGINMENU_Init(void) {
    s32 unused[2]; // unused, but the original has room for it on the stack

    SysMenuSetCursorMovement(&g_BginMenuTables[0], 0, 0, 1, 3, 0, 0, 1, 3, 0, 0, 0, 1, 0);
    SysMenuSetCursorMovement(&g_BginMenuTables[1], 0, 0, 1, 3, 0, 0, 1, 9, 0, 0, 0, 0, 0);
    g_BginMenuState = 0;
}

// Placeholder screen: only the cursor moves, Cross goes back to the main menu.
void BGINMENU_Main(void) {
    s32 unused[4]; // unused, but the original has room for it on the stack
    s32 i;

    SysMenuDrawMenuList(g_MenuRenderBufferIndex);
    if (g_BginMenuState == 0) {
        SysMenuDrawCursor(0, g_BginWindows[1].y + g_BginMenuTables[0].row * 64 + 32);
    }
    SysMenuDrawString(16, 11, g_BginUnderConstruction, TEXT_WHITE);
    for (i = 0; i < LEN(g_BginWindows); i++) {
        SysMenuDrawWindow(&g_BginWindows[i]);
    }
    SysMenuHandleButtons(&g_BginMenuTables[g_BginMenuState]);
    if (g_Pad0KeysRepeat & PAD_CROSS) {
        SysMenuSetMenuListAnimation(MENU_LIST_LEAVING_MENU, 0);
        SysMenuLoadMenuFileById(YAMA_NONE);
    }
}

void BGINMENU_Exit(void) {}

// Nothing calls this.
static s32 CountEquippedMateria(s32 charId) {
    s32 i;
    s32 count;

    for (i = 0, count = 0; i < NUM_MATERIA_ROW; i++) {
        if (Savemap.party[charId].materia_weapon[i] != MATERIA_EMPTY) {
            count++;
        }
    }

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (Savemap.party[charId].materia_armor[i] != MATERIA_EMPTY) {
            count++;
        }
    }

    return count;
}

static s32 BankRead16(BankU16* p) { return p->lo | (p->hi << 8); }

static void BankWrite16(BankU16* p, u16 value) {
    p->lo = value;
    p->hi = value >> 8;
}

// Scales the current HP of the first five characters by a ratio out of 65535 held in
// memory_bank_2[116..125], never dropping below 1.
void BGINMENU_ScalePartyHp(void) {
    s32 i;
    s32 scaled;

    for (i = 0; i < 5; i++) {
        scaled = Savemap.party[i].curHP * BankRead16((BankU16*)&Savemap.memory_bank_2[116] + i) / 65535;
        if (scaled <= 0) {
            scaled = 1;
        }
        Savemap.party[i].curHP = scaled;
    }
}

// Removes one mastered copy of the materia from the party's slots or the inventory.
static void RemoveMasteredMateria(s32 materiaId) {
    s32 i, j;

    materiaId |= MATERIA_AP_MASTER << 8;

    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if (Savemap.party[i].materia_weapon[j] == materiaId) {
                    Savemap.party[i].materia_weapon[j] = MATERIA_EMPTY;
                    return;
                }
            }
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if (Savemap.party[i].materia_armor[j] == materiaId) {
                    Savemap.party[i].materia_armor[j] = MATERIA_EMPTY;
                    return;
                }
            }
        }
    }

    for (j = 0; j < MAX_MATERIA_COUNT; j++) {
        if (Savemap.materia[j] == materiaId) {
            Savemap.materia[j] = MATERIA_EMPTY;
            return;
        }
    }
}

// Looks through the slots of every character in the party's reach and the inventory.
// Materia is stored as id | (ap << 8), an AP of 0xFFFFFF marks a mastered one.
static s32 PartyHasMasteredMateria(s32 materiaId) {
    s32 i, j;
    u32 materia;
    u32 ap;

    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                materia = Savemap.party[i].materia_weapon[j];
                ap = MATERIA_AP(materia);
                if (ap == MATERIA_AP_MASTER && MATERIA_ID(materia) == materiaId) {
                    return 1;
                }
            }
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                materia = Savemap.party[i].materia_armor[j];
                ap = MATERIA_AP(materia);
                if (ap == MATERIA_AP_MASTER && MATERIA_ID(materia) == materiaId) {
                    return 1;
                }
            }
        }
    }

    for (j = 0; j < MAX_MATERIA_COUNT; j++) {
        materia = Savemap.materia[j];
        ap = MATERIA_AP(materia);
        if (ap == MATERIA_AP_MASTER && MATERIA_ID(materia) == materiaId) {
            return 1;
        }
    }

    return 0;
}

// Same search, mastered or not.
static s32 PartyHasMateria(s32 materiaId) {
    s32 i, j;

    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if (MATERIA_ID(Savemap.party[i].materia_weapon[j]) == materiaId) {
                    return 1;
                }
            }
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if (MATERIA_ID(Savemap.party[i].materia_armor[j]) == materiaId) {
                    return 1;
                }
            }
        }
    }

    for (j = 0; j < MAX_MATERIA_COUNT; j++) {
        if (MATERIA_ID(Savemap.materia[j]) == materiaId) {
            return 1;
        }
    }

    return 0;
}

// Tells the field script, in memory_bank_5[111], whether the party has every materia
// a master materia (0 magic, 1 summon, 2 command) or Bahamut ZERO (3) is given for.
void BGINMENU_CheckMasterMateria(s32 kind) {
    s32 i;

    Savemap.memory_bank_5[111] = 0;
    switch (kind) {
    case 0:
        for (i = 0; i < LEN(g_MagicMateriaIds); i++) {
            if (!PartyHasMasteredMateria(g_MagicMateriaIds[i])) {
                return;
            }
        }
        break;
    case 1:
        for (i = 0; i < LEN(g_SummonMateriaIds); i++) {
            if (!PartyHasMasteredMateria(g_SummonMateriaIds[i])) {
                return;
            }
        }
        break;
    case 2:
        for (i = 0; i < LEN(g_CommandMateriaIds); i++) {
            if (!PartyHasMasteredMateria(g_CommandMateriaIds[i])) {
                return;
            }
        }
        break;
    case 3:
        for (i = 0; i < LEN(g_BahamutMateriaIds); i++) {
            if (!PartyHasMateria(g_BahamutMateriaIds[i])) {
                return;
            }
        }
        break;
    }
    Savemap.memory_bank_5[111] = 1;
}

// Trades the mastered materia for the master materia. Bahamut ZERO is given for nothing in return.
void BGINMENU_AddMasterMateria(s32 kind) {
    s32 i;

    switch (kind) {
    case 0:
        for (i = 0; i < LEN(g_MagicMateriaIds); i++) {
            RemoveMasteredMateria(g_MagicMateriaIds[i]);
        }
        SysMenuAddMateria(MATERIA_MASTER_MAGIC);
        break;
    case 1:
        for (i = 0; i < LEN(g_SummonMateriaIds); i++) {
            RemoveMasteredMateria(g_SummonMateriaIds[i]);
        }
        SysMenuAddMateria(MATERIA_MASTER_SUMMON);
        break;
    case 2:
        for (i = 0; i < LEN(g_CommandMateriaIds); i++) {
            RemoveMasteredMateria(g_CommandMateriaIds[i]);
        }
        SysMenuAddMateria(MATERIA_MASTER_COMMAND);
        break;
    case 3:
        SysMenuAddMateria(MATERIA_BAHAMUT_ZERO);
        break;
    }
}
