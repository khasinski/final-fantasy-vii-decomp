//! PSYQ=3.6 CC1=2.7.2 G=8 COMM=true
#ifndef RETAIL_JP
// The start of yamada.c, complete, because its first function is too short to be found alone.
#include "main/main_private.h"

extern Yamada g_YamadaTable[YAMADA_FILE_NUM];

// obtain file sector from a YamadaFile
s32 SystemGetFileLBA(s32 fileNo) { return g_YamadaTable[fileNo].loc; }

static void SeekSector(s32 sectorNo) { SysCdromStartSeek(sectorNo, NULL); }

static void SeekYamadaFile(s32 fileNo) { SeekSector(g_YamadaTable[fileNo].loc); }
#endif
