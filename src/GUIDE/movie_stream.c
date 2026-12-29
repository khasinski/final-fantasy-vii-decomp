//! PSYQ=3.5 O=1 G=8 COMM=true
#include "movie.h"
#include "file.h"
#include "stream.h"
#include <libetc.h>
#include <libgpu.h>
#include <libpress.h>
#include <libsnd.h>

// Reads a film from the disc, decodes it and copies parts of every slice to the screen.
// The buffer holds two frames of run-length data, one slice of pixels and the ring of the CD library.

#define SLICE_WIDTH 16
#define TIMEOUT 0x800000
#define RING_SECTORS 32
#define SECTORS_PER_FRAME 10

enum { PAD_MOUSE = 1, PAD_STANDARD = 4 };
enum { MOUSE_BUTTONS = 0xC };

typedef struct {
    u_long* runs[2];
    s32 runsIndex;
    u8* pixels;
    RECT frame[2];
    s32 frameIndex;
    RECT slice;
    s32 frameDone;
} GuideDecoder;

// The film counts 34 bytes for each port, but the driver writes the packet of the second port after 32.
typedef struct {
    u8 status;
    u8 id;
    u8 buttonsHi;
    u8 buttonsLo;
    u8 dx;
    u8 dy;
    u8 payload[28];
} GuideStreamPad;

extern GuideStreamPad g_PadPackets[2];

GuideDecoder g_Decoder;
extern volatile s32 StCdIntrFlag;

s16 g_StreamPart;
s32 g_StreamEnd;
s16 g_StreamRgb24;
GuideStreamPart* g_StreamParts;
s16 g_StreamPartCount;
s16 g_StreamTop;
u8* g_StreamBuffer;
s32 g_StreamSkipButtons;
u_long* g_StreamRing;
CdlLOC g_StreamPosition;
s16 g_StreamDone;
u_long* g_StreamData;
StHEADER* g_StreamHeader;
s32 g_StreamFrame;
s16 g_StreamSkipped;
s16 g_StreamLeft, g_StreamRight;
s32 g_StreamWidth;
s32 g_StreamHeight;

void GuideStopStream(void);
void GuideInitDecoder(GuideDecoder* decoder, s32 x0, s32 y0, s32 x1, s32 y1);
void GuideStartStream(CdlLOC* position, s32 start, s32 end, void (*onSlice)(void), void (*onEnd)(void));
void GuideShowSlice(void);
s32 GuideDecodeFrame(GuideDecoder* decoder);
u_long* GuideNextFrame(GuideDecoder* decoder);
void GuideWaitForFrame(GuideDecoder* decoder, s32 mode);
void GuideReadStream(CdlLOC* position);

// The width in 16-bit pixels of video memory.
s16 GuideStreamPixels(s16 width) {
    if (g_StreamRgb24) {
        return width * 3 / 2;
    }
    return width;
}

void GuideSetStreamTop(s32 top) {
    g_StreamTop = top;
}

s32 GuideReadStreamPad(void) {
    s32 buttons = 0;

    if (g_PadPackets[0].status == 0) {
        if (g_PadPackets[0].id >> 4 == PAD_STANDARD) {
            buttons = (~g_PadPackets[0].buttonsLo & 0xFF) | ((g_PadPackets[0].buttonsHi << 8) ^ 0xFF00);
        } else {
            buttons = 0;
        }
    }
    return buttons;
}

s32 GuideReadStreamMouse(s32 port) {
    s32 state = 0;

    if (g_PadPackets[port].status == 0) {
        if (g_PadPackets[port].id >> 4 == PAD_MOUSE) {
            state = (~g_PadPackets[port].buttonsLo & MOUSE_BUTTONS) | (g_PadPackets[port].dx << 16) |
                    (g_PadPackets[port].dy << 24);
        } else {
            state = 0;
        }
    }
    return state;
}

void GuideStepStream(void) {
    DecDCTin(g_Decoder.runs[g_Decoder.runsIndex], g_StreamRgb24 + 2);
    DecDCTout((u_long*)g_Decoder.pixels, g_Decoder.slice.w * g_Decoder.slice.h / 2);
    GuideDecodeFrame(&g_Decoder);
    if (g_StreamSkipButtons) {
        if (GuideReadStreamPad() & g_StreamSkipButtons) {
            g_StreamDone = 1;
            g_StreamSkipped = 1;
        }
        if (GuideReadStreamMouse(0) & MOUSE_BUTTONS) {
            g_StreamDone = 1;
            g_StreamSkipped = 1;
        }
    }
    if (g_StreamDone) {
        GuideStopStream();
    }
}

s32 GuideStreamBusy(s16 poll) {
    if (g_StreamDone) {
        return 0;
    }
    if (!poll) {
        GuideWaitForFrame(&g_Decoder, 0);
        return 0;
    }
    return g_Decoder.frameDone == 0;
}

void GuideStopStream(void) {
    u8 param[8];

    DecDCToutCallback(NULL);
    StCdIntrFlag = 0;
    CdDataCallback(NULL);
    CdReadyCallback(NULL);
    param[0] = CdlModeSpeed;
    CdControlB(CdlPause, NULL, NULL);
    CdControlB(CdlSetmode, param, NULL);
    CdRead(5, (u_long*)g_StreamBuffer, CdlModeSpeed);
    CdReadSync(0, NULL);
    CdSync(0, param);
    ResetGraph(3);
}

void GuideInitDecoder(GuideDecoder* decoder, s32 x0, s32 y0, s32 x1, s32 y1) {
    u8* runs0 = g_StreamBuffer;
    u8* runs1 = runs0 + 0x25800;
    u8* pixels = runs0 + 0x4B000;

    g_StreamRing = (u_long*)(runs0 + 0x4E000);
    decoder->runs[0] = (u_long*)runs0;
    decoder->runs[1] = (u_long*)runs1;
    decoder->runsIndex = 0;
    decoder->pixels = pixels;
    decoder->frameIndex = 0;
    decoder->frameDone = 0;
    decoder->frame[0].x = x0;
    decoder->frame[0].y = y0;
    decoder->frame[0].w = GuideStreamPixels(640);
    decoder->frame[0].h = 240;
    decoder->frame[1].x = x1;
    decoder->frame[1].y = y1;
    decoder->frame[1].w = GuideStreamPixels(640);
    decoder->frame[1].h = 240;
    decoder->slice.x = x0;
    decoder->slice.y = y0;
    decoder->slice.w = GuideStreamPixels(SLICE_WIDTH);
    decoder->slice.h = 240;
}

// The same code as GuideAdvancePosition.
#define FROM_BCD(value) (((value) >> 4) * 10 + ((value) & 15))
#define TO_BCD(value) (((value) / 10) * 16 + (value) % 10)

void GuideSkipSectors(CdlLOC* pos, s32 sectors) {
    s32 frame, second, minute;
    s32 carry, minutes, frames, seconds, bcd;
    u8 value;

    value = pos->sector;
    frame = FROM_BCD(value);
    value = pos->second;
    second = FROM_BCD(value);
    value = pos->minute;
    minute = FROM_BCD(value);

    frames = frame + sectors;
    if (frames >= 75) {
        frame = frames / 75;
        carry = frame;
        frame = frames % 75;
        seconds = second + carry;
        if (seconds >= 60) {
            second = seconds / 60;
            minutes = second;
            second = seconds % 60;
            minute += minutes;
        } else {
            second = seconds;
        }
    } else {
        frame = frames;
    }

    // Separate temporaries preserve the register allocation of the BCD conversions.
    bcd = frame;
    pos->sector = TO_BCD(bcd);
    bcd = second / 10;
    bcd *= 16;
    pos->second = bcd + second % 10;
    pos->minute = TO_BCD(minute);
}

void GuideStartStream(CdlLOC* position, s32 start, s32 end, void (*onSlice)(void), void (*onEnd)(void)) {
    DecDCTReset(0);
    g_StreamDone = 0;
    g_StreamSkipped = -1;
    DecDCToutCallback(onSlice);
    StSetRing(g_StreamRing, RING_SECTORS);
    StSetStream(g_StreamRgb24, start, end, NULL, onEnd);
    if (start != 1) {
        GuideSkipSectors(position, start * SECTORS_PER_FRAME - 4);
    }
    GuideReadStream(position);
}

// Plays a film from its first frame. The Guide does not call it.
void GuideOpenStreamAtStart(char* path, s32 end, s32 rgb24, u8* buffer, s32 skipButtons, GuideStreamPart* parts,
                            s16 count) {
    CdlFILE file;

    g_StreamRgb24 = rgb24 != 0;
    g_StreamEnd = end - 5;
    g_StreamPartCount = count;
    g_StreamParts = parts;
    g_StreamTop = 0;
    g_StreamBuffer = buffer;
    g_StreamSkipButtons = skipButtons;
    SsSetSerialVol(SS_SERIAL_A, g_StreamLeft, g_StreamRight);
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    if (!GuideFindIndexedFile(&file, path)) {
        StopCallback();
        return;
    }
    g_StreamPosition.minute = file.pos.minute;
    g_StreamPosition.second = file.pos.second;
    g_StreamPosition.sector = file.pos.sector;
    GuideInitDecoder(&g_Decoder, 0, 0, 0, 0);
    GuideStartStream(&g_StreamPosition, 1, end, GuideShowSlice, NULL);
    GuideDecodeFrame(&g_Decoder);
}

void GuideOpenStream(char* path, s32 start, s32 end, s32 rgb24, u8* buffer, s32 skipButtons, GuideStreamPart* parts,
                     s16 count) {
    CdlFILE file;

    g_StreamRgb24 = rgb24 != 0;
    g_StreamEnd = end - 5;
    g_StreamPartCount = count;
    g_StreamParts = parts;
    g_StreamTop = 0;
    g_StreamBuffer = buffer;
    g_StreamSkipButtons = skipButtons;
    SsSetSerialVol(SS_SERIAL_A, g_StreamLeft, g_StreamRight);
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    if (!GuideFindIndexedFile(&file, path)) {
        StopCallback();
        return;
    }
    g_StreamPosition.minute = file.pos.minute;
    g_StreamPosition.second = file.pos.second;
    g_StreamPosition.sector = file.pos.sector;
    GuideInitDecoder(&g_Decoder, 0, 0, 0, 0);
    GuideStartStream(&g_StreamPosition, start, end, GuideShowSlice, NULL);
    GuideDecodeFrame(&g_Decoder);
}

// The decoder has finished a slice: copy its visible parts and start the next one.
void GuideShowSlice(void) {
    RECT slice = g_Decoder.slice;
    RECT target;

    if (g_StreamRgb24 && StCdIntrFlag) {
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    target.w = slice.w;
    slice.y += g_StreamTop;
    for (g_StreamPart = 0; g_StreamPart < g_StreamPartCount; g_StreamPart++) {
        if (g_StreamParts[g_StreamPart].visible && GuideStreamPixels(g_StreamParts[g_StreamPart].x) <= slice.x &&
            slice.x < GuideStreamPixels(g_StreamParts[g_StreamPart].x + g_StreamParts[g_StreamPart].width) &&
            !g_StreamDone) {
            target.x =
                slice.x + GuideStreamPixels(g_StreamParts[g_StreamPart].screenX - g_StreamParts[g_StreamPart].x);
            target.y = g_StreamParts[g_StreamPart].screenY + g_StreamTop;
            target.h = g_StreamParts[g_StreamPart].height;
            LoadImage(&target, (u_long*)(g_StreamParts[g_StreamPart].y * GuideStreamPixels(2 * SLICE_WIDTH) +
                                         g_Decoder.pixels));
            DrawSync(0);
        }
    }
    g_Decoder.slice.x += g_Decoder.slice.w;
    if (g_Decoder.slice.x < g_Decoder.frame[g_Decoder.frameIndex].x + g_Decoder.frame[g_Decoder.frameIndex].w) {
        DecDCTout((u_long*)g_Decoder.pixels, g_Decoder.slice.w * g_Decoder.slice.h / 2);
    } else {
        g_Decoder.frameDone = 1;
        g_Decoder.frameIndex = g_Decoder.frameIndex == 0;
        g_Decoder.slice.x = g_Decoder.frame[g_Decoder.frameIndex].x;
        g_Decoder.slice.y = g_Decoder.frame[g_Decoder.frameIndex].y;
    }
}

s32 GuideDecodeFrame(GuideDecoder* decoder) {
    s32 tries = TIMEOUT;
    u_long* data;

    while ((data = GuideNextFrame(decoder)) == NULL) {
        if (--tries == 0) {
            return -1;
        }
    }
    decoder->runsIndex = decoder->runsIndex == 0;
    DecDCTvlc(data, decoder->runs[decoder->runsIndex]);
    StFreeRing(data);
    return 0;
}

u_long* GuideNextFrame(GuideDecoder* decoder) {
    s32 tries = TIMEOUT;

    while (StGetNext(&g_StreamData, (u_long**)&g_StreamHeader)) {
        if (--tries == 0) {
            return NULL;
        }
    }
    g_StreamFrame = g_StreamHeader->frameCount;
    if (g_StreamFrame >= g_StreamEnd) {
        g_StreamDone = 1;
        g_StreamSkipped = 0;
    }
    if (g_StreamData[0] != g_StreamHeader->dummy1 || g_StreamData[1] != g_StreamHeader->dummy2) {
        StFreeRing(g_StreamData);
        return NULL;
    }
    if (g_StreamWidth != g_StreamHeader->width || g_StreamHeight != g_StreamHeader->height) {
        g_StreamWidth = g_StreamHeader->width;
        g_StreamHeight = g_StreamHeader->height;
        g_StreamHeight = (g_StreamHeader->height + 15) / 16 * 16;
    }
    decoder->frame[0].w = decoder->frame[1].w = GuideStreamPixels(g_StreamWidth);
    decoder->frame[0].h = decoder->frame[1].h = g_StreamHeader->height;
    decoder->slice.h = g_StreamHeight;
    return g_StreamData;
}

void GuideWaitForFrame(GuideDecoder* decoder, s32 mode) {
    volatile s32 tries = TIMEOUT;

    while (decoder->frameDone == 0) {
        if (--tries == 0) {
            decoder->frameDone = 1;
            decoder->frameIndex = decoder->frameIndex == 0;
            decoder->slice.x = decoder->frame[decoder->frameIndex].x;
            decoder->slice.y = decoder->frame[decoder->frameIndex].y;
        }
    }
    decoder->frameDone = 0;
}

void GuideReadStream(CdlLOC* position) {
    while (!CdControl(CdlSeekL, (u8*)position, NULL)) {
    }
    while (!CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT)) {
    }
}
