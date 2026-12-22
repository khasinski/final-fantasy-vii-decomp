//! PSYQ=3.3 CC1=2.7.2
#include <menu/savemenu.h>

// Work buffers the save menu and the title menu share.
u_long g_SaveCharClutBackup[0x183];
u_long g_SaveFontVramBackup[0xA00];
MemcardFileHeader g_SaveFileHeader;
MemcardSaveFile g_SaveFile;
u8 g_MemCardSlotStatus[NUM_CARD_SLOTS][3];
s32 g_SaveWriteRemaining;
u_long g_SaveAvatarVramBackup[0xB40];
