//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

// The arguments of the window scripts are functions: what a menu or a text shows and how long it waits.

void* g_WindowTextPtr;
s16 g_ItemKind, g_PagerSelection, g_MenuSelection, g_Ride, g_GallerySet;

extern char g_RideText[], g_MonsterTextBuf[], g_MonsterPageNumber[];
extern GuideChoice g_ItemKindChoices[], g_PagerChoices[], g_MonsterMenuChoices[], g_RideChoices[], g_GalleryChoices[];

#define ARGUMENT(name, type, value)                                                                                    \
    type name(GuideWindow* window) { return value; }

// The script goes round without an end and waits one frame each time.
#define ROUND(name)                                                                                                    \
    ARGUMENT(name##Loop, s32, 1)                                                                                       \
    ARGUMENT(name##Timeout, s32, 1)                                                                                    \
    ARGUMENT(name##Pressed, s32, 0)                                                                                    \
    ARGUMENT(name##Held, s32, 0)

#define TEXT(name, text)                                                                                               \
    ARGUMENT(name##Column, s32, 0)                                                                                     \
    ARGUMENT(name##Row, s32, 0)                                                                                        \
    ARGUMENT(name##Text, void*, text)                                                                                  \
    ROUND(name)

#define MENU(name, choices, count, selection)                                                                          \
    ARGUMENT(name##Choices, void*, choices)                                                                            \
    ARGUMENT(name##Count, s32, count)                                                                                  \
    ARGUMENT(name##Selection, s32, selection)                                                                          \
    ARGUMENT(name##Vertical, s32, 1)                                                                                   \
    ARGUMENT(name##Confirm, s32, 0)                                                                                    \
    ARGUMENT(name##Cancel, s32, 0x40)                                                                                  \
    ROUND(name)

TEXT(GuideMapName, g_RideText)
MENU(GuideItemKinds, g_ItemKindChoices, 5, g_ItemKind)
MENU(GuidePager, g_PagerChoices, 3, g_PagerSelection)
MENU(GuideMonsterMenu, g_MonsterMenuChoices, 3, g_MenuSelection)
TEXT(GuideWindowText, g_WindowTextPtr)
TEXT(GuideMonsterText, g_MonsterTextBuf)
TEXT(GuideMonsterPageNumber, g_MonsterPageNumber)
MENU(GuideRides, g_RideChoices, 10, g_Ride)
MENU(GuideGalleries, g_GalleryChoices, 9, g_GallerySet)
