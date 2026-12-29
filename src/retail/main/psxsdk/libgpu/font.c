//! PSYQ=3.3
//! GUIDE: PSYQ=4.0 COMM=true
// Provenance: written here from the disassembly, see docs/sdk-sources.md.

#include <common.h>
#include <libetc.h>
#include <libgte.h>
#include <libgpu.h>

#define MAX_STREAMS 8
#define MAX_CHARACTERS 1024

typedef struct {
    TILE background; // its code is 0 if there is none
    DR_MODE mode;    // also the start of the list of packets
    int size;        // characters that fit
    SPRT_8* sprites;
    char* text;
    int length;
    int fit; // the background gets the size of the text
} FontStream;

typedef u_char* FontArguments;
#define va_start(ap, last) ((ap) = (u_char*)&(last) + 4)
#define va_arg(ap, type) (*(*(type**)&(ap))++)

extern int (*GPU_printf)();
extern u_long g_FontPicture[128 + 512]; // palette and pixels, not included here
extern char* g_FontDigits;             // 0123456789ABCDEF

FontStream g_FontStreams[MAX_STREAMS];
int g_FontStreamCount;
int g_FontDumpStream;
int g_FontCharacterCount; // of all streams
char g_FontText[MAX_CHARACTERS];
SPRT_8 g_FontSprites[MAX_CHARACTERS];
u_short g_FontTexturePage, g_FontPalette;

void* memset(void* s, int c, int n);
int strlen(char* s);

void SetDumpFnt(int id) {
    // The original accepts the next unopened stream as well.
    if (id >= 0 && id <= g_FontStreamCount) {
        g_FontDumpStream = id;
        GPU_printf = FntPrint;
    }
}

void FntLoad(int tx, int ty) {
    g_FontPalette = LoadClut2(g_FontPicture, tx, ty + 128);
    g_FontTexturePage = LoadTPage(&g_FontPicture[128], 0, 0, tx, ty, 128, 32);
    g_FontStreamCount = 0;
    memset(g_FontStreams, 0, sizeof(g_FontStreams));
}

#define BACKGROUND (&g_FontStreams[g_FontStreamCount].background)

int FntOpen(int x, int y, int w, int h, int isbg, int n) {
    RECT window;
    SPRT_8* sprite;
    int i;

    if (g_FontStreamCount >= MAX_STREAMS) {
        return -1;
    }
    if (g_FontStreamCount == 0) {
        g_FontCharacterCount = 0;
    }
    g_FontStreams[g_FontStreamCount].fit = w == 0;
    if (g_FontCharacterCount + n > MAX_CHARACTERS) {
        n = MAX_CHARACTERS - g_FontCharacterCount;
    }
    window.x = 0;
    window.y = 0;
    window.w = 256;
    window.h = 256;
    SetDrawMode(&g_FontStreams[g_FontStreamCount].mode, 0, 0, g_FontTexturePage, &window);
    if (isbg) {
        SetTile(BACKGROUND);
        setRGB0(BACKGROUND, 0, 0, 0);
        SetSemiTrans(BACKGROUND, isbg == 2);
    }
    setXY0(BACKGROUND, x, y);
    setWH(BACKGROUND, w, h);
    g_FontStreams[g_FontStreamCount].size = n;
    g_FontStreams[g_FontStreamCount].length = 0;
    g_FontStreams[g_FontStreamCount].text = &g_FontText[g_FontCharacterCount];
    g_FontStreams[g_FontStreamCount].sprites = &g_FontSprites[g_FontCharacterCount];
    g_FontStreams[g_FontStreamCount].text[0] = 0;
    sprite = g_FontStreams[g_FontStreamCount].sprites;
    for (i = 0; i < n; i++, sprite++) {
        SetSprt8(sprite);
        sprite->clut = g_FontPalette;
    }
    g_FontCharacterCount += n;
    return g_FontStreamCount++;
}

// Draws the text and empties the stream. ~cRGB changes the color, with a digit for each part.
u_long* FntFlush(int id) {
    FontStream* stream;
    DR_MODE* list;
    SPRT_8* sprite;
    char* text;
    int widest = 0;
    int bottom;
    int r = 128, g = 128, b = 128;
    int size, fit;
    int x, y, right;
    int c, newLine;
    short top;
    u_char u, v;

    if (id < 0 || id >= g_FontStreamCount) {
        id = g_FontDumpStream;
        if (g_FontStreams[id].text == NULL) {
            return NULL;
        }
    }
    stream = &g_FontStreams[id];
    list = &stream->mode;
    text = stream->text;
    size = stream->size;
    x = stream->background.x0;
    y = stream->background.y0;
    right = x + stream->background.w;
    bottom = y + stream->background.h;
    sprite = stream->sprites;
    fit = stream->fit;
    TermPrim(list);
    for (; *text != 0 && size != 0; text++, size--) {
        newLine = 0;
        switch (*text) {
        case '~':
            text++;
            if (*text == 'c') {
                r = (*++text - '0') * 16;
                g = (*++text - '0') * 16;
                b = (*++text - '0') * 16;
            }
            break;
        case '\t':
            x += 32;
            if (x >= right && !fit) {
                newLine = 1;
            }
            break;
        case '\n':
            newLine = 1;
            break;
        default:
            if (*text >= 'a' && *text <= 'z') {
                c = *text - 'a' + 'A' - ' ';
            } else {
                c = *text - ' ';
            }
            u = c % 16 * 8;
            v = c / 16 * 8;
            setUV0(sprite, u, v);
            setXY0(sprite, x, y);
            setRGB0(sprite, r, g, b);
            AddPrim(list, sprite++);
            x += 8;
            if (x >= right && !fit) {
                newLine = 1;
            }
            break;
        case ' ':
            x += 8;
            if (x >= right && !fit) {
                newLine = 1;
            }
            break;
        }
        if (newLine) {
            if (widest < x) {
                widest = x;
            }
            y += 8;
            x = stream->background.x0;
            if (y >= bottom) {
                break;
            }
        }
    }
    if (stream->background.code) {
        AddPrim(list, &stream->background);
        if (fit) {
            stream->background.w = widest - stream->background.x0;
            top = stream->background.y0 - 8;
            stream->background.h = y - top;
        }
    }
    DrawOTag((u_long*)list);
    stream->length = 0;
    stream->text[0] = 0;
    return (u_long*)list;
}

// The library checks the limit after writing. An overfull stream can overwrite the next stream's first byte.
#define PUT(c)                                                                                                         \
    stream->text[stream->length++] = (c);                                                                              \
    if (stream->length > stream->size) {                                                                               \
        return -1;                                                                                                     \
    }

// The first argument is the number of the stream. Without it, it is the format, and the stream is that of SetDumpFnt.
int FntPrint(const char* id, ...) {
    char buffer[512];
    FontArguments ap;
    FontStream* stream;
    u_char* fmt;
    char* p;
    int c, sign;
    u_char zero;
    int width, length;
    u_long n;

    va_start(ap, id);
    if ((int)id < 0 || (int)id >= g_FontStreamCount) {
        fmt = (u_char*)id;
        id = (char*)g_FontDumpStream;
        if (g_FontStreams[(int)id].text == NULL) {
            return -1;
        }
    } else {
        fmt = va_arg(ap, u_char*);
    }
    stream = &g_FontStreams[(int)id];
    if (stream->length > stream->size) {
        return -1;
    }
    for (; (c = *fmt) != 0; fmt++) {
        if (c != '%') {
            PUT(c);
            continue;
        }
        c = *++fmt;
        if (c == '%') {
            PUT(c);
            continue;
        }
        width = 0;
        zero = c == '0';
        for (;; fmt++) {
            c = *fmt;
            if (c < '0' || c > '9') {
                break;
            }
            width = width * 10 + (c - '0');
        }
        if (width <= 0) {
            width = 1;
        }
        p = buffer + sizeof(buffer);
        switch (c) {
        case 'd':
            n = va_arg(ap, int);
            sign = 0;
            if ((int)n < 0) {
                n = -n;
                sign = '-';
            }
            length = 0;
            do {
                *--p = n % 10 + '0';
                n /= 10;
                length++;
            } while (length == 0 || n != 0);
            if (sign) {
                *--p = sign;
                length++;
            }
            break;
        case 'x':
        case 'X':
            n = va_arg(ap, int);
            length = 0;
            do {
                *--p = g_FontDigits[n & 0xF];
                n >>= 4;
                length++;
            } while (length == 0 || n != 0);
            if (zero) {
                while (length < width) {
                    *--p = '0';
                    length++;
                }
            }
            break;
        case 'c':
            *--p = va_arg(ap, int);
            length = 1;
            break;
        case 's':
            p = va_arg(ap, char*);
            length = strlen(p);
            break;
        }
        for (; length < width; width--) {
            PUT(' ');
        }
        while (length--) {
            PUT(*p++);
        }
    }
    stream->text[stream->length] = 0;
    return stream->length;
}
