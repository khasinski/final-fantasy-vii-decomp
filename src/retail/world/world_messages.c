//! PSYQ=3.3 CC1=2.6.3
// The messages of the world map: names of the regions, words of the party, help for the vehicles and for saving.
// \xEA, \xEC and \xF2 are the names of Cloud, Tifa and Cid, \xE7 is a new line, \xFE with \xD5 or \xD7 a colour
// until \xFE\xD9. No script shows 44, 46 and 48, except 48 in the French release.
#include "world_messages.h"

#define OFFSET_OF(type, field) ((s32)&((type*)0)->field)

u32 g_WorldMessages[2] = {0, 0};
WorldMessageFile g_WorldMessageFile = {{
    NUM_MESSAGES,
    {
#define MESSAGE(id, text) OFFSET_OF(WorldMessageFile, list.texts.message##id),
#include MESSAGES_FILE
#undef MESSAGE
    },
    {
#define MESSAGE(id, text) text,
#include MESSAGES_FILE
#undef MESSAGE
    },
}};
