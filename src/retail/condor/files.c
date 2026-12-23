//! PSYQ=3.3
// Where the files of Fort Condor are on the retail discs. The numbers of CondorLoadFile are places in this table.
#include <common.h>
#include "retail_files.h"

typedef struct {
    s32 sector;
    s32 size;
} CondorFile;

#ifdef RETAIL_JP
#define CONDOR_DISC_FILE(jp, later) {LBA_FIELD_##jp, SIZE_FIELD_##jp}
#else
#define CONDOR_DISC_FILE(jp, later) {LBA_MINI_##later, SIZE_MINI_##later}
#endif

CondorFile g_CondorFiles[7] = {
    CONDOR_DISC_FILE(CONDOR0_LZS, CONDOR0_LZS), CONDOR_DISC_FILE(CONDOR1_LZS, CONDOR1_LZS),
    CONDOR_DISC_FILE(CONDOR2_LZS, CONDOR2_LZS), CONDOR_DISC_FILE(CONDOR3_LZS, CONDOR3_LZS),
    CONDOR_DISC_FILE(DATA_BIN, DATA_BIN),       CONDOR_DISC_FILE(CONDOR4_LZS, CONDOR4_LZS),
    CONDOR_DISC_FILE(END_BIN, CDREND_BIN),
};
