#ifndef SAVEVARS_H
#define SAVEVARS_H

// Named offsets into Savemap.memory_bank_1..4 shared across main, menus, and overlays.

// memory_bank_1
#define BANK1_JOIN_LEVEL 2
#define BANK1_MENU_LOCKS 24
#define BANK1_BATTLE_ESCAPES_LO 26
#define BANK1_BATTLE_ESCAPES_HI 27
#define BANK1_KEY_ITEMS 0x40
#define BANK1_MAGIC_TYPES_SHOWN 75 // bit 0: summon, bit 1: enemy skill

// memory_bank_2
#define BANK2_PARTY_BACKUP 9 // 3 bytes

// memory_bank_3
#define BANK3_CHOCOBO_NAME 0 // 6 bytes
#define BANK3_EQUIPMENT_LOCKED 0x6F

// memory_bank_4
#define BANK4_SAVE_CRYSTAL_FLAGS 0x60
#define BANK4_PLACE_NAME 104 // 24 bytes

#endif
