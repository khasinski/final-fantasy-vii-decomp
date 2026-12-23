//! PSYQ=3.6 CC1=2.7.2 COMM=true

#include <game.h>
#include <libetc.h>

// The scene picker of the battle ROM with the larger text buffer of the retail game.
// The rest is the code of the demos, src/PREVIEWS/overlays/brom/brom.c.

#define FILE_BUFFER 0x801B0000
#define SCENE_ID_MAX 1023
#define SCENE_ID_DIGITS 4
#define KEY_REPEAT_DELAY 9

void SysMenuTestLauncher(void);
void SysMenuLoadPartyLimits(void);
void LoadBackground(void);

extern u8 text_scene[8];
extern u8 text_id[8];
extern RECT text_box;
extern u8 prim_buffer[2][0x2000];
extern OT_TYPE ot[2];

void ScenePickerMain(void) {
    u8 text[0x60];
    s32 i;
    u32 j;
    u32 prev;
    u32 pad;
    u32 pressed;
    s32 repeat;
    s32 done;
    s32 sceneId;
    s32 buf;
    s32 n;

    sceneId = g_BattleParams.sceneId;
    done = 0;
    g_BattleParams.mode = 0;
    InputUpdateBattleKeyStates();
    InputUpdateBattleKeyStates();
    for (i = 0; i < NUM_PARTY; i++) {
        SysInitPlayerStatFromEquip(i);
        SysInitPlayerStatFromMateria((u8)i);
    }
    SysCalcTotalLureGilPreempVal();
    while (!done) {
        repeat = 0;
        prev = 0;
        SysLoadYamadaFile(4, (void*)FILE_BUFFER, LoadBackground);
        SystemCdWaitCallback(NULL);
        buf = 0;
        for (;;) {
            pad = InputReadPadsRaw();
            pressed = (prev ^ pad) & pad;
            ClearOTag(&ot[buf], 1);
            SysMenuSetOtag(&ot[buf]);
            SysMenuSetPoly(prim_buffer[buf]);
            if (prev == pad) {
                if (repeat++ >= KEY_REPEAT_DELAY) {
                    pressed = prev;
                }
            } else {
                repeat = 0;
            }
            prev = pad;
            if (pressed & PAD_SELECT) {
                done = 1;
                break;
            }
            if (pressed & (PAD_START | PAD_CIRCLE)) {
                g_BattleParams.mode = 0x8000;
                done = 1;
                break;
            }
            if (!(pressed & PAD_CIRCLE)) {
                if (pressed & PAD_TRIANGLE) {
                    SysInitPlayerStatFromEquip(0);
                    SysInitPlayerStatFromMateria(0);
                    SysInitPlayerStatFromEquip(1);
                    SysInitPlayerStatFromMateria(1);
                    SysInitPlayerStatFromEquip(2);
                    SysInitPlayerStatFromMateria(2);
                    SysCalcTotalLureGilPreempVal();
                    SysMenuTestLauncher();
                    SysMenuLoadPartyLimits();
                    SysInitPlayerStatFromEquip(0);
                    SysInitPlayerStatFromMateria(0);
                    SysInitPlayerStatFromEquip(1);
                    SysInitPlayerStatFromMateria(1);
                    SysInitPlayerStatFromEquip(2);
                    SysInitPlayerStatFromMateria(2);
                    SysCalcTotalLureGilPreempVal();
                    break;
                }
                if (pressed & PAD_UP) {
                    sceneId++;
                } else if (pressed & PAD_DOWN) {
                    sceneId--;
                } else if (pressed & PAD_LEFT) {
                    if (sceneId >= 0) {
                        sceneId += 10;
                    } else {
                        sceneId = 0;
                    }
                } else if (pressed & PAD_RIGHT) {
                    sceneId -= 10;
                }
            }
            if (sceneId < 0) {
                sceneId = 0;
            } else if (sceneId > SCENE_ID_MAX) {
                sceneId = SCENE_ID_MAX;
            }
            n = sceneId;
            for (j = 0; j < LEN(text_id); j++) {
                text[j] = text_id[j];
            }
            i = SCENE_ID_DIGITS;
            while (n != 0) {
                text[--i] += n % 10;
                n /= 10;
            }
            SysMenuDraw8widthFont(text_box.x, 178, text_scene, 0);
            SysMenuDraw8widthFont(text_box.x + 48, 178, text, 0);
            ClearImage(&text_box, 255, 255, 255);
            DrawOTag(&ot[buf]);
            buf ^= 1;
            DrawSync(0);
            VSync(2);
        }
    }
    g_BattleParams.sceneId = sceneId;
}
