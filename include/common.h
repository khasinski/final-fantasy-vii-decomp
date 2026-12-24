#ifndef COMMON_H
#define COMMON_H

#ifndef NULL
#define NULL 0
#endif

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

#define LEN(x) ((s32)(sizeof(x) / sizeof(*(x))))
// Sector and size of a file, for the file tables
#define DISC_FILE(name) LBA_##name, SIZE_##name

#endif
