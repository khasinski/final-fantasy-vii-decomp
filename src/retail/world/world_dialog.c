//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The windows of the world map are those of the field, with a single window and without the event debugger.
#define WORLD_DIALOG
#define NUM_WINDOWS 1
#define NUM_WINDOW_PARAMS 4
#define WINDOW_BUFFER_LENGTH 8
#if !defined(RETAIL_JP) && !defined(RETAIL_JP_INT)
#define NAME_LENGTH 9
#endif

// That of the field is a variable of the executable.
#define g_FieldText g_WorldDialogText

#include "../../PREVIEWS/overlays/field/field_dialog.c"
