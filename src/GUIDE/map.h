#ifndef GUIDE_MAP_H
#define GUIDE_MAP_H

#include "monster.h"

// The maps of the world and of the towns: a picture with areas the cursor can choose.

// libgs: a background made of cells
typedef struct {
    u8 cellw, cellh;
    u16 ncellw, ncellh;
    void* base;
    u16* index;
} GsMAP;

typedef struct {
    u32 attribute;
    s16 x, y;
    s16 w, h;
    s16 scrollx, scrolly;
    u8 r, g, b;
    GsMAP* map;
    s16 mx, my;
    s16 scalex, scaley;
    s32 rotate;
} GsBG;

// Town map entries can point to a shop inventory or a list of lift destinations.
typedef struct {
    s32 kind;
    s16 list;  // weapon owner, materia colour or destination town
    s16 index; // item within the list, shop heading or floor name
} GuideTownChoice;

enum { CHOICE_HEADING = 5, CHOICE_FLOOR }; // after the item kinds

typedef struct {
    s16 x0, y0, x1, y1;
    s16 kind;
    s16 town;
    union {
        char* name;
        GuideTownChoice* choices;
    } data;
} GuideMapArea;

// The kinds of an area. The marks of a town map have kinds of their own.
enum { AREA_BACK = 0x10, AREA_TOWN = 0x13, AREA_CLOSED_TOWN = 0x14, AREA_LABEL = 0x20 };
enum {
    AREA_WORLD = 0x11,
    AREA_LEAVE = 0x12,
    AREA_PART = 0x15,
    AREA_GALLERY = 0x17,
    AREA_THUMBNAIL = 0x30,
    AREA_HERE = 0x40,
    AREA_NOTE = 0x41,
    AREA_FLOORS = 0x50,
    AREA_FLOORS_BEHIND = 0x51,
    AREA_LIFT_OUTSIDE = 0x55,
    AREA_LIFT = 0x56,
    AREA_SAVE_POINT = 0x80,
    AREA_PEOPLE = 0x90,
    AREA_RIDE = 0xA0
};

typedef struct {
    GuideMapArea* areas;
    s8 count;
    u8 marks; // two arrows of the map, and in the high half which one of several equal areas was the exit
    u32 offset;
    u32 subOffset;
    u32 unknown10;
    u32 thumbnailOffset, thumbnailSize;
    u32 pictureOffset, pictureSize;
} GuideMap;

s32 GuideUpdateTownChoiceInput(void);
void GsSortBg(GsBG* bg, GsOT* table, u16 depth);
char* strtok(char* text, const char* delimiters);
void GuidePrintNow(GuideWindow* window, u8* text);
void GuidePlayMapProgram11(void);
void GuidePlayMapCancel(void);
void GuidePlayMapAccept(void);
void GuidePlayMapZoom(void);
void GuidePlayMapBlend(void);
void GuidePlayMapFade(void);
void GuideCopyMapAreas(GuideMap* map, GuideMapArea* areas);

#endif
