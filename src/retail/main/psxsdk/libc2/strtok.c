//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
// Provenance: written here from the disassembly, see docs/sdk-sources.md.
#include "common.h"

// Where the next call continues, NULL behind the last word
static char* next = NULL;

// The next word of the text, which is cut in place
char* strtok(char* text, const char* delimiters) {
    const char* d;
    char c;
    s32 found;
    char* word;

    if (text == NULL) {
        text = next;
        if (text == NULL) {
            return NULL;
        }
    }
    while ((c = *text++) != 0) {
        found = 0;
        for (d = delimiters; *d != 0; d++) {
            if (*d == c) {
                found = 1;
                break;
            }
        }
        if (!found) {
            break;
        }
    }
    if (c == 0) {
        next = NULL;
        return NULL;
    }
    word = text - 1;
    for (;;) {
        c = *text++;
        if (c == 0) {
            break;
        }
        for (d = delimiters; *d != 0; d++) {
            if (*d == c) {
                text[-1] = 0;
                next = text;
                return word;
            }
        }
    }
    next = NULL;
    return word;
}
