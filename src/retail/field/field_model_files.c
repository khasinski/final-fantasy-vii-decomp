//! PSYQ=3.3 CC1=2.6.3
// Where the shared field models and the faces are on the disc. The demos have their own places in field_camera.c.
#include <game.h>
#include "retail_files.h"

#define DISC_FILE(name) {LBA_FIELD_##name, SIZE_FIELD_##name}

// LoadLocalFieldModelAndInitAll takes the model file from the disc if this is set, else from the load buffer.
const u8 g_FieldModelLoadOptions = 0;

Yamada global_model_files[] = {
    DISC_FILE(CLOUD_BCX), DISC_FILE(EARITH_BCX), DISC_FILE(BALLET_BCX), DISC_FILE(TIFA_BCX),    DISC_FILE(RED_BCX),
    DISC_FILE(CID_BCX),   DISC_FILE(YUFI_BCX),   DISC_FILE(KETCY_BCX),  DISC_FILE(VINCENT_BCX),
};
Yamada face_texture_file = DISC_FILE(FIELD_TDB);
