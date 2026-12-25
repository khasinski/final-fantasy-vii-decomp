//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

// Debug console on the serial port

#include "main/main_private.h"
#include <kernel.h>
#include <libapi.h>
#include <romio.h>

void AddSIO(void);
void DelSIO(void);
s32 printf(char* fmt, ...);

s32 g_DebugConsoleReady = 0;
u8* g_HexDigits = "0123456789abcdef";

// -1 when closed; the input is never opened
static s32 g_DebugInputFd;
static s32 g_DebugOutputFd;
static s32 g_DebugInputEvent;
static s32 g_DebugOutputEvent;
static s32 g_DebugLineLength;
static s32 g_DebugFieldLength;
static u8 g_DebugLine[0x100];
static u8 g_DebugField[0x20]; // text of one format argument

static void DebugWrite(u8* text, s32 length) {
    if (g_DebugOutputFd != -1) {
        write(g_DebugOutputFd, text, length);
        WaitEvent(g_DebugOutputEvent);
    }
}

static void DebugPutDecimal(s32 value) {
    if (value < 0) {
        g_DebugField[g_DebugFieldLength++] = '-';
        value = -value;
    }
    if (value >= 10) {
        DebugPutDecimal(value / 10);
    }
    g_DebugField[g_DebugFieldLength++] = value % 10 + '0';
}

static void DebugPutHex(u32 value) {
    if (value >= 16) {
        DebugPutHex(value >> 4);
    }
    g_DebugField[g_DebugFieldLength++] = g_HexDigits[value & 0xF];
}

static void DebugPutString(u8* text) {
    while (*text) {
        g_DebugField[g_DebugFieldLength++] = *text++;
    }
}

// Moves the field to the end of the line
static void DebugFlushField(void) {
    s32 i;

    for (i = 0; i < g_DebugFieldLength; i++) {
        g_DebugLine[g_DebugLineLength++] = g_DebugField[i];
    }
}

// Fills the line with what the field lacks to the width
static void DebugPadOutput(u8 c, s32 width) {
    s32 i;

    if (!(g_DebugFieldLength < width)) {
        width = 0;
    } else {
        width -= g_DebugFieldLength;
    }
    for (i = 0; i < width; i++) {
        g_DebugLine[g_DebugLineLength++] = c;
    }
}

static void DebugFlushPadded(s32 pad, s32 width, s32 padFirst) {
    if (padFirst) {
        DebugPadOutput(pad, width);
        DebugFlushField();
    } else {
        DebugFlushField();
        DebugPadOutput(pad, width);
    }
}

// Prints a format string and the arguments after it: %d, %x, %s with '-', '0' and a width, and %c, which ignores them.
// Without '-' or '0' the text goes to the left
static void DebugFormat(char** args) {
    u8* fmt = (u8*)args[0];
    s32* arg = (s32*)args + 1;
    s32 width;
    s32 i;
    s32 pad;
    s32 padFirst;

    if (g_DebugConsoleReady == 0) {
        return;
    }
    g_DebugLineLength = 0;
    for (i = 0; fmt[i] != 0; i++) {
        pad = ' ';
        width = 0;
        padFirst = 0;
        switch (fmt[i]) {
        case '%':
            if (fmt[i + 1] == '-') {
                padFirst = 1;
                i++;
            }
            while (fmt[i + 1] >= '0' && fmt[i + 1] <= '9') {
                if (width == 0 && fmt[i + 1] == '0') {
                    pad = '0';
                    padFirst = 1;
                }
                width *= 10;
                width += fmt[i + 1] - '0';
                i++;
            }
            g_DebugFieldLength = 0;
            switch (fmt[i + 1]) {
            case 'd':
                DebugPutDecimal(*arg++);
                i++;
                DebugFlushPadded(pad, width, padFirst);
                break;
            case 'x':
                DebugPutHex(*arg++);
                i++;
                DebugFlushPadded(pad, width, padFirst);
                break;
            case 's':
                DebugPutString((u8*)*arg++);
                i++;
                DebugFlushPadded(' ', width, padFirst);
                break;
            case 'c':
                i++;
                g_DebugLine[g_DebugLineLength++] = *arg++;
                break;
            default:
                g_DebugLine[g_DebugLineLength++] = fmt[i];
                break;
            }
            break;
        case '\\':
            switch (fmt[i + 1]) {
            case '%':
            case '\\':
                g_DebugLine[g_DebugLineLength++] = fmt[i + 1];
                i++;
                break;
            case 'n':
            case 'r':
                i++;
                g_DebugLine[g_DebugLineLength++] = '\n';
                break;
            default:
                g_DebugLine[g_DebugLineLength++] = fmt[i];
                break;
            }
            break;
        default:
            g_DebugLine[g_DebugLineLength++] = fmt[i];
            break;
        }
    }
    DebugWrite(g_DebugLine, g_DebugLineLength);
}

void DebugPrintf(char* fmt, ...) { DebugFormat(&fmt); }

void DebugPrintfTo(s32 unused, char* fmt, ...) { DebugFormat(&fmt); }

void DebugHexDump(u8* data, s32 size) {
    s32 i;

    for (i = 0; i < size; i++) {
        if ((i & 0xF) == 0) {
            if (i != 0) {
                printf("\n");
            }
            printf("+%06x  ", (u32)(data + i) & 0xFFFFFF);
        } else if ((i & 7) == 0) {
            printf("- ");
        }
        printf("%02x ", data[i]);
    }
    printf("\n");
}

void DebugConsoleOpen(void) {
    g_DebugInputFd = -1;
    g_DebugOutputFd = -1;
    AddSIO();
    g_DebugOutputEvent = OpenEvent(HwSIO, EvSpIOEW, EvMdNOINTR, NULL);
    if (g_DebugOutputEvent != -1 && EnableEvent(g_DebugOutputEvent) == 1) {
        g_DebugOutputFd = open("sio:", O_WRONLY);
        if (g_DebugOutputFd != -1) {
            // @bug prints nothing, g_DebugConsoleReady is still 0
            DebugPrintf("\nFinal Fantasy VII Debug Console.\n");
        }
    }
    g_DebugConsoleReady = 1;
}

void DebugConsoleClose(void) {
    if (g_DebugInputFd != -1) {
        close(g_DebugInputFd);
        CloseEvent(g_DebugInputEvent);
    }
    if (g_DebugOutputFd != -1) {
        close(g_DebugOutputFd);
        CloseEvent(g_DebugOutputEvent);
    }
    DelSIO();
    g_DebugConsoleReady = 0;
}
