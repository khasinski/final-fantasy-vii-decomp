//! PSYQ=3.3 CC1=2.6.3
// The messages of the world map: names of the regions, words of the party, help for the vehicles and for saving.
// \xEA, \xEC and \xF2 are the names of Cloud, Tifa and Cid, \xE7 is a new line, \xFE with \xD5 or \xD7 a colour
// until \xFE\xD9. No script shows 44, 46 and 48, except 48 in the French release.
#include "world_private.h"

#if defined(RETAIL_JP)
#define MESSAGES_FILE "messages/ja.inc"
#define MESSAGES_SIZE 0x800
#elif defined(RETAIL_JP_INT)
#define MESSAGES_FILE "messages/ja_int.inc"
#elif defined(RETAIL_PAL_DE)
#define MESSAGES_FILE "messages/de.inc"
#elif defined(RETAIL_PAL_FR)
#define MESSAGES_FILE "messages/fr.inc"
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define MESSAGES_FILE "messages/es.inc"
#else
#define MESSAGES_FILE "messages/en.inc"
#endif
#ifndef MESSAGES_SIZE
#define MESSAGES_SIZE 0x1000
#endif
#define NUM_MESSAGES 62
#define OFFSET_OF(type, field) ((s32)&((type*)0)->field)

typedef struct {
#define MESSAGE(id, text) u8 message##id[sizeof((u8[])text)];
#include MESSAGES_FILE
#undef MESSAGE
} WorldTexts;

typedef struct {
    s16 count;
    s16 offsets[NUM_MESSAGES]; // from the start of the file
    WorldTexts texts;
    u8 unused[MESSAGES_SIZE - sizeof(s16) * (1 + NUM_MESSAGES) - sizeof(WorldTexts)];
} WorldMessageFile;

u32 g_WorldMessages[2] = {0, 0}; // instead of the header of a field script
WorldMessageFile g_WorldMessageFile = {
    NUM_MESSAGES,
    {
#define MESSAGE(id, text) OFFSET_OF(WorldMessageFile, texts.message##id),
#include MESSAGES_FILE
#undef MESSAGE
    },
    {
#define MESSAGE(id, text) text,
#include MESSAGES_FILE
#undef MESSAGE
    },
};
