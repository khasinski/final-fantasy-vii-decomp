//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include <game.h>
#include "retail_files.h"

#define RETAIL_FIELD
#define DISC_FILE(name) LBA_##name, SIZE_##name
#include "../../PREVIEWS/overlays/field/field_camera.c"
