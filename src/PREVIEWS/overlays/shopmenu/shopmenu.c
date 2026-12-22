//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"

#define SHOP_MASTER_PRICE_RATE 70 // a mastered materia sells for this many times its price

typedef enum {
    SHOP_STATE_COMMAND,       // "Buy", "Sell" or "Exit"
    SHOP_STATE_BUY,           // the list of goods
    SHOP_STATE_SELL_ITEM,     // the item inventory
    SHOP_STATE_SELL_MATERIA,  // the materia inventory
    SHOP_STATE_BUY_QUANTITY,  // how many to buy
    SHOP_STATE_SELL_QUANTITY, // how many to sell
    SHOP_STATE_SELL,          // "Item" or "Materia"
} ShopState;

typedef enum {
    SHOP_COMMAND_BUY,
    SHOP_COMMAND_SELL,
    SHOP_COMMAND_EXIT,
} ShopCommand;

typedef enum {
    SHOP_FADE_DONE = -1,
    SHOP_FADE_IN = 0,
    SHOP_FADE_ACTIVE = 1,
    SHOP_FADE_OUT = 2,
} ShopFadeState;

typedef enum {
    SHOP_ENTRY_ITEM,
    SHOP_ENTRY_MATERIA,
    SHOP_ENTRY_NONE,
} ShopEntryType;

typedef enum {
    SHOP_GEAR_NONE,
    SHOP_GEAR_WEAPON,
    SHOP_GEAR_ARMOR,
} ShopGearType;

// Rows of g_ShopText.
typedef enum {
    SHOP_TEXT_COMMANDS,
    SHOP_TEXT_GIL,
    SHOP_TEXT_OWNED,
    SHOP_TEXT_EQUIPPED,
    SHOP_TEXT_TOTAL,
    SHOP_TEXT_QUANTITY,
    SHOP_TEXT_SELL_KIND,
    SHOP_TEXT_GIL_AFTER,
    SHOP_TEXT_MASTER_PRICE,
    SHOP_TEXT_PRICE,
} ShopText;

// What the shopkeeper says.
typedef enum {
    SHOP_MESSAGE_WELCOME,
    SHOP_MESSAGE_BUY,
    SHOP_MESSAGE_BUY_QUANTITY,
    SHOP_MESSAGE_SELL,
    SHOP_MESSAGE_SELL_QUANTITY,
} ShopMessage;

typedef struct {
    s16 type; // ShopEntryType
    s32 id;
} ShopEntry;

typedef struct {
    u8 title;
    u8 messageSet;
    s16 count;
    ShopEntry entries[10];
} Shop;

typedef struct {
    u32 item[0x180];
    u32 materia[129];
} ShopPrices;

u8 g_ShopTitles[8][20] = {
    _S("アイテムショップ"),
    _S("武器屋"),
    _S("アイテム屋"),
    _S("マテリア屋"),
    _S("よろず屋"),
    _S("やおや"),
    _S("アクセサリー屋"),
    _S("どうぐ屋"),
};
u8 g_ShopMessages[5][10][20] = {
    {
        _S("いらっしゃいませ！"),
        _S("なにをかいますか？！"),
        _S("いくつかいますか？！"),
        _S("なにをうりますか？！"),
        _S("いくつうりますか？！"),
        _S("まいど　どーも！"),
        _S("ありがとうございました！"),
        _S("お金が足りませんね！"),
        _S(""),
    },
    {
        _S("いらっしゃいませ！"),
        _S("なにほしいねん？！"),
        _S("いくついるねん？！"),
        _S("なに売ってくれん？！"),
        _S("いくつ売るねん？！"),
        _S("おおきに！"),
        _S("またきてや！"),
        _S("にーちゃん足らへんで！"),
        _S(""),
    },
    {
        _S("よくきたな！"),
        _S("さっさときめてくれ？！"),
        _S("なんこかうんだ？！"),
        _S("なに売ろってんだ？！"),
        _S("いくつ売ろってんだ？！"),
        _S("あんがとよ！"),
        _S("ちょくちょく、顔出せよ！"),
        _S("金持ってねーじゃねーか！"),
        _S(""),
    },
    {
        _S("おいでやす！"),
        _S("なんにしなはりやす？！"),
        _S("なんぼいりなはります？！"),
        _S("なに売っておくれでやす？！"),
        _S("なんぼ売っておくれでやす？！"),
        _S("ありがとやす！"),
        _S("あんじょう、ごひいきに！"),
        _S("おあしがたりまへんなぁ！"),
        _S(""),
    },
    {
        _S("いらっしゃいアル！"),
        _S("なんにするアルか？！"),
        _S("いくつ買うアルか？！"),
        _S("なに売るアルか？！"),
        _S("いくつ売るアルか？！"),
        _S("ありがとうアル！"),
        _S("またくるよろしアルね！"),
        _S("お金足りないアルよ！"),
        _S(""),
    },
};
Shop g_Shops[80] = {
    {
        1,
        0,
        3,
        {
            {0, 257},
            {0, 161},
            {0, 20},
        },
    },
    {
        2,
        0,
        4,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {0, 70},
        },
    },
    {
        2,
        0,
        7,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {1, 49},
            {1, 50},
            {1, 52},
            {1, 53},
        },
    },
    {
        1,
        0,
        2,
        {
            {0, 258},
            {0, 20},
        },
    },
    {
        2,
        0,
        4,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {0, 70},
        },
    },
    {
        3,
        0,
        4,
        {
            {1, 49},
            {1, 50},
            {1, 52},
            {1, 53},
        },
    },
    {
        1,
        0,
        5,
        {
            {0, 191},
            {0, 145},
            {0, 161},
            {0, 258},
            {0, 259},
        },
    },
    {
        3,
        0,
        5,
        {
            {1, 49},
            {1, 50},
            {1, 52},
            {1, 53},
            {1, 16},
        },
    },
    {
        2,
        0,
        9,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {0, 12},
            {0, 52},
            {0, 13},
            {0, 14},
            {0, 1},
            {0, 70},
        },
    },
    {
        4,
        0,
        7,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {0, 20},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {0, 52},
            {0, 70},
        },
    },
    {
        1,
        0,
        5,
        {
            {0, 129},
            {0, 162},
            {0, 146},
            {0, 192},
            {0, 259},
        },
    },
    {
        2,
        0,
        7,
        {
            {0, 0},
            {0, 7},
            {0, 8},
            {0, 52},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        3,
        0,
        5,
        {
            {1, 51},
            {1, 60},
            {1, 36},
            {1, 37},
            {1, 54},
        },
    },
    {
        5,
        0,
        6,
        {
            {0, 64},
            {0, 65},
            {0, 66},
            {0, 67},
            {0, 68},
            {0, 69},
        },
    },
    {
        5,
        0,
        10,
        {
            {0, 81},
            {0, 82},
            {0, 83},
            {0, 84},
            {0, 64},
            {0, 65},
            {0, 66},
            {0, 67},
            {0, 68},
            {0, 69},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 7},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        3,
        0,
        4,
        {
            {1, 49},
            {1, 52},
            {1, 50},
            {1, 53},
        },
    },
    {
        1,
        0,
        5,
        {
            {0, 259},
            {0, 0},
            {0, 7},
            {0, 20},
            {0, 70},
        },
    },
    {
        1,
        0,
        5,
        {
            {0, 129},
            {0, 162},
            {0, 146},
            {0, 192},
            {0, 176},
        },
    },
    {
        2,
        0,
        9,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 8},
            {0, 52},
            {0, 12},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        3,
        0,
        5,
        {
            {1, 37},
            {1, 56},
            {1, 53},
            {1, 54},
            {1, 55},
        },
    },
    {
        1,
        0,
        6,
        {
            {0, 130},
            {0, 147},
            {0, 163},
            {0, 193},
            {0, 177},
            {0, 216},
        },
    },
    {
        6,
        0,
        2,
        {
            {0, 299},
            {0, 300},
        },
    },
    {
        3,
        0,
        5,
        {
            {1, 49},
            {1, 50},
            {1, 52},
            {1, 51},
            {1, 60},
        },
    },
    {
        2,
        0,
        2,
        {
            {0, 0},
            {0, 7},
        },
    },
    {
        1,
        0,
        4,
        {
            {0, 265},
            {0, 260},
            {0, 277},
            {0, 53},
        },
    },
    {
        3,
        0,
        7,
        {
            {1, 54},
            {1, 55},
            {1, 53},
            {1, 56},
            {1, 49},
            {1, 50},
            {1, 52},
        },
    },
    {
        2,
        0,
        9,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 9},
            {0, 8},
            {0, 52},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        1,
        0,
        3,
        {
            {0, 260},
            {0, 135},
            {0, 53},
        },
    },
    {
        7,
        0,
        3,
        {
            {0, 0},
            {0, 7},
            {0, 70},
        },
    },
    {
        4,
        0,
        6,
        {
            {1, 58},
            {0, 10},
            {0, 11},
            {0, 9},
            {0, 13},
            {0, 14},
        },
    },
    {
        8,
        0,
        10,
        {
            {0, 0},
            {0, 7},
            {0, 3},
            {0, 8},
            {0, 10},
            {0, 11},
            {0, 9},
            {0, 12},
            {0, 13},
            {0, 14},
        },
    },
    {
        4,
        0,
        3,
        {
            {0, 0},
            {0, 7},
            {0, 70},
        },
    },
    {
        1,
        0,
        9,
        {
            {0, 130},
            {0, 147},
            {0, 163},
            {0, 193},
            {0, 177},
            {0, 216},
            {0, 50},
            {0, 51},
            {0, 53},
        },
    },
    {
        2,
        0,
        9,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 70},
            {0, 10},
            {0, 11},
            {0, 9},
            {0, 13},
            {0, 14},
        },
    },
    {
        6,
        0,
        10,
        {
            {0, 300},
            {0, 299},
            {0, 298},
            {0, 291},
            {0, 303},
            {0, 312},
            {1, 57},
            {1, 65},
            {1, 54},
            {1, 58},
        },
    },
    {
        1,
        0,
        8,
        {
            {0, 131},
            {0, 148},
            {0, 164},
            {0, 194},
            {0, 178},
            {0, 217},
            {0, 230},
            {0, 261},
        },
    },
    {
        4,
        0,
        10,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
            {0, 10},
            {0, 11},
            {0, 9},
            {0, 13},
            {0, 14},
        },
    },
    {
        3,
        0,
        4,
        {
            {1, 0},
            {1, 1},
            {1, 57},
            {1, 58},
        },
    },
    {
        4,
        0,
        4,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 70},
        },
    },
    {
        1,
        0,
        6,
        {
            {0, 243},
            {0, 262},
            {0, 288},
            {0, 289},
            {0, 290},
            {0, 291},
        },
    },
    {
        2,
        0,
        10,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 70},
            {1, 62},
            {1, 59},
            {1, 65},
        },
    },
    {
        1,
        0,
        9,
        {
            {0, 137},
            {0, 149},
            {0, 165},
            {0, 195},
            {0, 179},
            {0, 202},
            {0, 231},
            {0, 218},
            {0, 244},
        },
    },
    {
        2,
        0,
        9,
        {
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 70},
            {0, 31},
            {0, 35},
            {0, 292},
        },
    },
    {
        2,
        0,
        8,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 10},
            {0, 70},
        },
    },
    {
        1,
        0,
        10,
        {
            {0, 133},
            {0, 150},
            {0, 166},
            {0, 180},
            {0, 219},
            {0, 232},
            {0, 204},
            {0, 245},
            {0, 70},
            {0, 1},
        },
    },
    {
        1,
        0,
        10,
        {
            {0, 134},
            {0, 151},
            {0, 167},
            {0, 181},
            {0, 220},
            {0, 233},
            {0, 205},
            {0, 246},
            {0, 264},
            {0, 268},
        },
    },
    {
        6,
        0,
        7,
        {
            {0, 293},
            {0, 307},
            {0, 308},
            {0, 309},
            {0, 301},
            {0, 302},
            {0, 303},
        },
    },
    {
        2,
        0,
        7,
        {
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 15},
            {0, 70},
        },
    },
    {
        3,
        0,
        5,
        {
            {1, 1},
            {1, 0},
            {1, 58},
            {1, 61},
            {1, 68},
        },
    },
    {
        2,
        0,
        7,
        {
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 70},
            {0, 54},
        },
    },
    {
        3,
        0,
        5,
        {
            {1, 39},
            {1, 42},
            {1, 41},
            {1, 68},
            {1, 23},
        },
    },
    {
        4,
        0,
        4,
        {
            {0, 79},
            {0, 80},
            {0, 62},
            {0, 63},
        },
    },
    {
        1,
        0,
        9,
        {
            {0, 163},
            {0, 147},
            {0, 193},
            {0, 177},
            {0, 216},
            {0, 229},
            {0, 201},
            {0, 203},
            {0, 242},
        },
    },
    {
        2,
        0,
        10,
        {
            {0, 221},
            {0, 222},
            {0, 206},
            {0, 210},
            {0, 247},
            {0, 248},
            {0, 182},
            {0, 183},
            {0, 196},
            {0, 197},
        },
    },
    {
        3,
        0,
        6,
        {
            {1, 3},
            {1, 55},
            {1, 0},
            {1, 62},
            {1, 59},
            {1, 23},
        },
    },
    {
        1,
        0,
        7,
        {
            {0, 136},
            {0, 132},
            {0, 168},
            {0, 169},
            {0, 153},
            {0, 154},
            {0, 198},
        },
    },
    {
        6,
        0,
        8,
        {
            {0, 265},
            {0, 156},
            {0, 172},
            {0, 225},
            {0, 234},
            {0, 235},
            {0, 236},
            {0, 251},
        },
    },
    {
        2,
        0,
        8,
        {
            {0, 138},
            {0, 171},
            {0, 155},
            {0, 185},
            {0, 224},
            {0, 237},
            {0, 209},
            {0, 250},
        },
    },
    {
        1,
        0,
        6,
        {
            {0, 170},
            {0, 184},
            {0, 223},
            {0, 249},
            {0, 238},
            {0, 54},
        },
    },
    {
        3,
        0,
        6,
        {
            {1, 49},
            {1, 50},
            {1, 52},
            {1, 51},
            {1, 61},
            {1, 60},
        },
    },
    {
        2,
        0,
        7,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        1,
        0,
        9,
        {
            {0, 54},
            {0, 262},
            {0, 267},
            {0, 288},
            {0, 289},
            {0, 290},
            {0, 291},
            {0, 305},
            {0, 311},
        },
    },
    {
        2,
        0,
        10,
        {
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
            {1, 62},
            {1, 59},
            {1, 65},
            {1, 39},
            {1, 41},
            {1, 42},
        },
    },
    {
        2,
        0,
        9,
        {
            {0, 263},
            {0, 266},
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 13},
            {0, 14},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
            {0, 70},
        },
    },
    {
        2,
        0,
        5,
        {
            {0, 0},
            {0, 1},
            {0, 7},
            {0, 3},
        },
    },
};
u8 g_ShopMateriaDiscardText[3][16] = {
    _S("ほんとうに、すてていいですか？"),
    _S("はい"),
    _S("いいえ"),
};
u8 g_ShopMateriaLockedText[16] = _S("セフィロス「・・・・・・」");
// MateriaText
u8 g_ShopMateriaText[42][16] = {
    _S("ぶ　き："),
    _S("ぼうぐ："),
    _S("アビリティリスト"),
    _S("そうびこうか"),
    _S("チェック"),
    _S("せいとん"),
    _S("おぼえたかず　　　／２４"),
    _S("ＡＰ"),
    _S("つぎのレベルまであと"),
    _S("ＭＡＳＴＥＲ"),
    _S("せいとん"),
    _S("すべてはずす"),
    _S("すてる"),
    _S(""),
    _S(""),
    _S("すばやさ　　　％ＵＰ"),
    _S("かばう　　　％ＵＰ"),
    _S("まりょく　　　％ＵＰ"),
    _S("うん　　　％ＵＰ"),
    _S("ＭＡＳＴＥＲ"),
    _S("ちから"),
    _S("たいりょく"),
    _S("まりょく"),
    _S("まほうぼうぎょ"),
    _S("すばやさ"),
    _S("うん"),
    _S("ＭＡＸＨＰ"),
    _S("ＭＡＸＭＰ"),
    _S("ＭＡＸＨＰ　　　％ＵＰ"),
    _S("ＭＡＸＭＰ　　　％ＵＰ"),
    _S("けいけんちＵＰ"),
    _S("ギルＵＰ"),
    _S("エンカウントりつＤＯＷＮ"),
    _S("エンカウントりつＵＰ"),
    _S("チョコボにあえる"),
    _S("せんせいりつＵＰ"),
    _S("えんきょりこうげき"),
    _S("ぜんたいこうげき"),
    _S("たたかうカウンター"),
    _S("ぜんたいこうげき"),
    _S("れんぞくこうげき"),
    _S("ＨＰＭＰチェンジ"),
};
s32 g_ShopFadeLevel = 255;
u8 g_ShopEquipText[24][14] = {
    _S("ぶ　き："),
    _S("ぼうぐ："),
    _S("アクセサリ："),
    _S("アクセサリ："),
    _S("ちから"),
    _S("すばやさ"),
    _S("たいりょく"),
    _S("せいしん"),
    _S("まりょく"),
    _S("うん"),
    _S("こうげきりょく"),
    _S("めいちゅうりつ"),
    _S("ぼうぎょりょく"),
    _S("かいひりつ"),
    _S("まほうこうげき"),
    _S("まほうぼうぎょ"),
    _S("まほうかいひりつ"),
    _S("マテリアあな"),
    _S("マテリアせいちょう"),
    _S("なし"),
    _S("つうじょう"),
    _S("２ばい"),
    _S("３ばい"),
    _S("うんこ"),
};
// the same without a terminator
u8 g_ShopEquipLockedText[16] = {90, 68, 166, 142, 88, 221, 206, 206, 206, 206, 206, 206, 222};
u8 g_ShopText[10][16] = {
    _S("かう　うる　でる"),
    _S("ギル"),
    _S("もっているかず"),
    _S("そうびしてるかず"),
    _S("ごうけい"),
    _S("いくつ"),
    _S("アイテム　マテリア"),
    _S("ばいきゃくごのギル"),
    _S("ＭＡＳＴＥＲのかいとりがく"),
    _S("ＡＰによるかいとりがく"),
};
ShopPrices g_ShopPriceTable = {
    {
        50, 300, 2, 1500, 2, 2, 2, 300, 80, 150, 150, 150, 100, 100, 100, 1000, 300, 1000, 2, 2, 80, 2, 2, 2, 2, 2,
        2, 2, 2, 2, 2, 800, 2, 2, 2, 800, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 500, 500, 50, 400, 1000, 2, 2, 2,
        2, 2, 2, 2, 5000, 3000, 1500, 1000, 800, 400, 250, 100, 500, 500, 500, 500, 500, 500, 500, 2, 2, 2000, 1500,
        600, 400, 200, 100, 10, 2, 500, 500, 500, 500, 500, 500, 500, 500, 50, 50, 50, 500, 50, 50, 50, 500, 500,
        500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
        500, 500, 120, 1000, 1500, 2800, 12000, 12000, 18000, 2200, 3800, 6500, 2800, 4200, 2, 2, 2, 2, 120, 320,
        750, 1200, 2500, 5800, 10000, 16000, 1800, 2700, 15000, 2200, 4200, 2, 2, 2, 120, 350, 950, 1400, 2700, 6300,
        12000, 18000, 2000, 3300, 16000, 3200, 3300, 2, 2, 2, 800, 1300, 2500, 6000, 11000, 17000, 2000, 3500, 14000,
        6000, 8000, 2, 2, 2, 140, 370, 800, 1300, 2600, 5800, 1800, 3200, 2500, 3800, 7500, 1200, 6500, 7500, 13000,
        19000, 7000, 7500, 16000, 3200, 6200, 2, 15000, 2, 2, 600, 1400, 2600, 6000, 12000, 18000, 2000, 3200, 14000,
        3000, 6000, 2, 2, 2, 500, 2400, 5500, 11000, 18000, 2300, 2800, 3300, 3000, 15000, 2, 2, 2, 1000, 3100, 6400,
        12000, 18000, 3500, 6800, 13000, 3000, 3300, 2, 2, 2, 0xF423F, 100, 160, 280, 350, 800, 1300, 2000, 3200,
        4800, 1800, 3700, 8000, 12000, 600, 800, 2, 2, 2, 1000, 950, 1500, 1300, 4800, 4800, 4800, 3800, 2, 2, 2, 2,
        2, 2, 7500, 3500, 7500, 4000, 10000, 10000, 2, 20000, 2, 2, 4000, 3000, 3000, 7000, 7500, 5000, 500, 7500, 2,
        8000, 8000, 8000, 2, 7500, 5000, 2, 9000, 2, 12000, 10000, 2, 2, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
    },
    {
        8000, 8000, 20000, 20000, 15000, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1000, 1, 1, 1, 1, 1, 1, 20000, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1200, 1000, 10000, 10000, 1, 10000, 10000, 1, 1, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        1, 600, 600, 1500, 600, 750, 1500, 3000, 3000, 6000, 5000, 10000, 1500, 8000, 10000, 8000, 20000, 6000,
        10000, 10000, 9000, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 255,
    },
};
s32 g_ShopState = -1;
// attack, defense
u8 g_ShopStatLabels[2][8] = {
    _S("こうげきりょく"),
    _S("ぼうぎょりょく"),
};
MenuRect g_ShopWindows[16] = {
    {0, 5, 250, 24},
    {0, 29, 364, 24},
    {0, 49, 248, 92},
    {0, 141, 364, 83},
    {0, 0, 0, 0},
    {0, 53, 364, 24},
    {244, 49, 120, 92},
    {146, 11, 96, 24},
    {0, 29, 364, 192},
    {143, 180, 118, 39},
    {140, 37, 109, 24},
    {0, 29, 364, 44},
    {0, 73, 364, 24},
    {0, 93, 222, 128},
    {218, 93, 146, 128},
    {246, 5, 118, 24},
};
MateriaInfo* g_ShopMateriaInfo;
ShopPrices* g_ShopPrices;
s32 g_ShopId;
s32 g_ShopTitleId;
s32 g_ShopMessageSet;
s32 g_ShopFlag;
s32 g_ShopFadeState;
s32 g_ShopBuffer;
OT_TYPE* g_ShopOt;
OT_TYPE g_ShopOtags[2];
MateriaInfo g_ShopMateriaInfoBuffer[256];
DRAWENV g_ShopDrawEnv[2];
DISPENV g_ShopDispEnv[2];
MenuTable g_ShopMenuTables[10]; // by ShopState
MenuScrollbar g_ShopScrollbar;
u8 g_ShopWork[16];
u_long g_ShopFontVramBackup[2560];
u_long g_ShopAvatarVramBackup[2880];
u_long g_ShopClutBackup[384];
s32 g_ShopQuantity;
s32 g_ShopPanelSlide; // frames until the sell window is in place

static void ShopPlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}

static void ShopDrawItemIcon(x, y, itemId, color)
s16 x;
s16 y;
s32 itemId;
s32 color; // not used
{
    s32 weaponId;
    u32 icon;
    s32 u;
    s32 v;

    if (itemId < INV_TYPE_ITEM_END) {
        icon = ITEM_ICON_ITEM;
    } else if (itemId < INV_TYPE_WEAPON_END) {
        weaponId = itemId - INV_TYPE_WEAPON_START;
        if (weaponId < WEAPON_INDEX_CLOUD_MAX) {
            icon = ITEM_ICON_SWORD;
        } else if (weaponId < WEAPON_INDEX_BARRET_MAX) {
            icon = ITEM_ICON_GUN_ARM;
        } else if (weaponId < WEAPON_INDEX_TIFA_MAX) {
            icon = ITEM_ICON_GLOVE;
        } else if (weaponId < WEAPON_INDEX_AERIS_MAX) {
            icon = ITEM_ICON_STAFF;
        } else if (weaponId < WEAPON_INDEX_RED_XIII_MAX) {
            icon = ITEM_ICON_CLIP;
        } else if (weaponId < WEAPON_INDEX_YUFFIE_MAX) {
            icon = ITEM_ICON_SHURIKEN;
        } else if (weaponId < WEAPON_INDEX_CAIT_SITH_MAX) {
            icon = ITEM_ICON_MEGAPHONE;
        } else if (weaponId < WEAPON_INDEX_VINCENT_MAX) {
            icon = ITEM_ICON_GUN;
        } else {
            icon = ITEM_ICON_SPEAR;
        }
    } else if (itemId < INV_TYPE_ARMOR_END) {
        icon = ITEM_ICON_ARMOR;
    } else {
        icon = ITEM_ICON_ACCESSORY;
    }
    u = (icon & 1) * 16 | ITEM_ICON_BASE_U;
    v = (icon >> 1) * 16 + ITEM_ICON_BASE_V;
    SysMenuDrawTexturedRect(x, y, u, v, ITEM_ICON_SIZE, ITEM_ICON_SIZE, ITEM_ICON_CLUT, 0);
}

static s32 ShopIsNegative(s32 x) { return x < 0; }

static s32 ShopAbs(s32 x) {
    if (x < 0) {
        x = -x;
    }
    return x;
}

// Lists the stat changes of the parsed materia.
static void ShopDrawMateriaStats(void) {
    s32 i;
    s32 line;
    s32 color;

    for (i = 0, line = 0; i < 8; i++) {
        if (g_ShopMateriaInfo->statBonus[i] != 0) {
            if (ShopIsNegative(g_ShopMateriaInfo->statBonus[i])) {
                SysMenuDrawSingleFontLetter(180, line * 11 + 152, FONT_MINUS, TEXT_WHITE);
                color = TEXT_RED;
            } else {
                SysMenuDrawSingleFontLetter(180, line * 11 + 152, FONT_PLUS, TEXT_WHITE);
                color = TEXT_YELLOW;
            }
            SysMenuDrawDigitsWithLeadingZeroes(188, line * 11 + 152, ShopAbs(g_ShopMateriaInfo->statBonus[i]), 2,
                                               color);
            SysMenuDraw8widthFont(120, line * 11 + 152, g_ShopMateriaText[MATERIA_TEXT_STATS + i], TEXT_WHITE);
            if (i >= 6) {
                SysMenuDrawSingleFontLetter(202, line * 11 + 152, FONT_PERCENT, TEXT_WHITE);
            }
            line++;
        }
    }
    SysMenuSetDrawMode(0, 1, 0x1F, NULL);
}

// Describes a materia: its element, stars, AP, abilities and stat changes. The
// Enemy Skill materia shows its known skills in a list that scrolls with frame.
static void ShopDrawMateriaInfo(s32 materia, s32 frame, DRAWENV* env) {
    RECT rect;
    s32 id;
    u8* elements;
    s32 color;
    s32 i;
    s32 j;
    s32 line;
    s32 skill;
    s32 skills;
    s32 row;
    s32 scroll;
    u32 ap;

    id = MATERIA_ID(materia);
    if (materia == MATERIA_EMPTY) {
        return;
    }
    elements = SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_ELEMENTS, KERNEL_NAME);
    j = g_MateriaData[id].elementIndex;
    if (j < 9) {
        SysMenuDrawSingleLetter(38, 118, TEXT_YELLOW, (elements[j * 2 + 1] << 8) | elements[j * 2]);
    }
    SysMenuDrawString(30, 100, SysGetMateriaName(id), TEXT_WHITE);
    color = SysMenuGetMateriaColorByType(id);
    SysMenuDrawTexturedRect(16, 100, 128, 32, 16, 16, color, 0);
    if (id != MATERIA_MASTER_COMMAND && id != MATERIA_MASTER_MAGIC && id != MATERIA_MASTER_SUMMON &&
        id != MATERIA_ENEMY_SKILL) {
        for (i = 0; i < g_ShopMateriaInfo->maxStars; i++) {
            if (i < g_ShopMateriaInfo->stars) {
                SysMenuDrawTexturedRect(i * 15 + 124, 99, 144, 32, 16, 16, color, 0);
            } else {
                SysMenuDrawTexturedRect(i * 15 + 124, 99, 144, 48, 16, 16, color, 0);
            }
        }
        SysMenuDrawDigitsWithoutLeadingZeroes(150, 126, g_ShopMateriaInfo->apToNextStar, 7, TEXT_WHITE);
        SysMenuDraw8widthFont(60, 126, g_ShopMateriaText[MATERIA_TEXT_NEXT_LEVEL], TEXT_CYAN);
        ap = MATERIA_AP(materia);
        if (ap != MATERIA_AP_MASTER) {
            SysMenuDrawDigitsWithoutLeadingZeroes(143, 114, ap, 8, TEXT_WHITE);
        } else {
            SysMenuDraw8widthFont(150, 114, g_ShopMateriaText[MATERIA_TEXT_MASTER], TEXT_WHITE);
        }
        SysMenuDraw8widthFont(124, 114, g_ShopMateriaText[MATERIA_TEXT_AP], TEXT_CYAN);
        SysMenuDraw8widthFont(8, 140, g_ShopMateriaText[MATERIA_TEXT_ABILITIES], TEXT_CYAN);
        SysMenuDraw8widthFont(112, 140, g_ShopMateriaText[MATERIA_TEXT_EQUIP_EFFECTS], TEXT_CYAN);
        SysMenuSetDrawMode(0, 1, 0x1F, NULL);
        switch (g_MateriaInfoType) {
        case MATERIA_ABILITY_MAGIC:
            for (i = 0, line = 0; i < 5; i++) {
                if (g_ShopMateriaInfo->attributes[i].value != 0xFF) {
                    color = g_ShopMateriaInfo->attributes[i].selected ? TEXT_WHITE : TEXT_GREY;
                    SysMenuDrawString(
                        24, line * 12 + 152,
                        SysKernGetString(KERNEL_TEXT_MAGIC, g_ShopMateriaInfo->attributes[i].value, KERNEL_NAME),
                        color);
                    line++;
                }
            }
            break;
        case MATERIA_ABILITY_SUMMON:
            SysMenuDrawString(20, 152,
                              SysKernGetString(KERNEL_TEXT_SUMMON, g_ShopMateriaInfo->attributes[0].value, KERNEL_NAME),
                              TEXT_WHITE);
            break;
        case MATERIA_ABILITY_COMMAND:
        case MATERIA_ABILITY_COMMAND2:
            for (i = 0, line = 0; i < 5; i++) {
                if (g_ShopMateriaInfo->attributes[i].value != 0xFF) {
                    color = g_ShopMateriaInfo->attributes[i].selected ? TEXT_WHITE : TEXT_GREY;
                    SysMenuDrawString(
                        24, line * 12 + 152,
                        SysKernGetString(KERNEL_TEXT_COMMAND, g_ShopMateriaInfo->attributes[i].value, KERNEL_NAME),
                        color);
                    line++;
                }
            }
            break;
        default:
            switch (id) {
            case MATERIA_MP_PLUS:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_MAX_MP_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(60, 152, g_ShopMateriaInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_HP_PLUS:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_MAX_HP_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(60, 152, g_ShopMateriaInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_SPEED_PLUS:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_SPEED_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(52, 152, g_ShopMateriaInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_MAGIC_PLUS:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_MAGIC_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(52, 152, g_ShopMateriaInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_LUCK_PLUS:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_LUCK_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(36, 152, g_ShopMateriaInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case MATERIA_COVER:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_COVER_UP], TEXT_WHITE);
                SysMenuDrawDigitsWithoutLeadingZeroes(44, 152, g_ShopMateriaInfo->attributes[0].selected, 3,
                                                      TEXT_YELLOW);
                break;
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                SysMenuDraw8widthFont(18, 152, g_ShopMateriaText[MATERIA_TEXT_EFFECTS + id], TEXT_WHITE);
                break;
            default:
                SysMenuDraw8widthFont(18, 152, SysGetMateriaName(id), TEXT_WHITE);
                break;
            }
            SysMenuSetDrawMode(0, 1, 0x1F, NULL);
            break;
        }
        ShopDrawMateriaStats();
    } else {
        switch (id) {
        case MATERIA_MASTER_MAGIC:
            break;
        case MATERIA_MASTER_SUMMON:
            break;
        case MATERIA_ENEMY_SKILL:
            SysMenuSetDrawMode(0, 1, 0x1F, NULL);
            setRECT(&rect, 0, 5, 364, 219);
            SysMenuSetDrawenv(env, &rect);
            skills = materia >> 8;
            for (i = 0; i < 7; i++) {
                for (j = 0; j < 2; j++) {
                    skill = i * 2 + j + (frame / 12) * 2;
                    row = i * 12;
                    scroll = frame % 12 - 144;
                    if ((skills >> (skill % NUM_ENEMY_SKILLS)) & 1) {
                        SysMenuDrawString(
                            j != 0 ? 122 : 29, row - scroll,
                            SysKernGetString(KERNEL_TEXT_ENEMY_SKILL, skill % NUM_ENEMY_SKILLS, KERNEL_NAME),
                            TEXT_WHITE);
                    }
                }
            }
            setRECT(&rect, 24, 143, 180, 73);
            SysMenuSetDrawenv(env, &rect);
            setRECT(&rect, 24, 142, 180, 75);
            SysMenuDrawScrollbarTrack(&rect);
            for (i = 0; i < NUM_ENEMY_SKILLS; i++) {
                if ((skills >> i) & 1) {
                    SysMenuDrawTexturedRect((i % 12) * 15 + 24, (i / 12) * 13 + 115, 144, 32, 16, 16, color, 0);
                } else {
                    SysMenuDrawTexturedRect((i % 12) * 15 + 24, (i / 12) * 13 + 115, 144, 48, 16, 16, color, 0);
                }
            }
            SysMenuSetDrawMode(0, 1, 0x1F, NULL);
            break;
        }
    }
}

// Darkens the screen by the fade level and moves the level by step. Returns the
// new level, 0 (clear) to 255 (black).
static s32 ShopDoFade(s32 step) {
    RECT rect;

    setTile(g_PolyPtr.tile);
    SetSemiTrans(g_PolyPtr.tile, 1);
    g_PolyPtr.tile->x0 = 0;
    g_PolyPtr.tile->y0 = 0;
    g_PolyPtr.tile->w = 384;
    g_PolyPtr.tile->h = 232;
    g_PolyPtr.tile->r0 = g_ShopFadeLevel;
    g_PolyPtr.tile->g0 = g_ShopFadeLevel;
    g_PolyPtr.tile->b0 = g_ShopFadeLevel;
    AddPrim(g_CurrentOT, g_PolyPtr.tile++);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x5F, &rect);
    g_ShopFadeLevel += step;
    if (g_ShopFadeLevel < 0) {
        g_ShopFadeLevel = 0;
    }
    if (g_ShopFadeLevel >= 256) {
        g_ShopFadeLevel = 255;
    }
    return g_ShopFadeLevel;
}

// Draws the empty materia slots of a weapon or armor.
static void ShopDrawMateriaSlots(s32 x, s32 y, u8* slots) {
    RECT rect;
    s32 i;

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE && (slots[i] == SLOT_LINK_RIGHT || slots[i] == SLOT_GROWTH_LINK_RIGHT)) {
            SysMenuDrawTexturedRect(x + i * 16 - 8, y, 112, 48, 16, 16, 1, 0);
        }
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE) {
            if (slots[i] >= SLOT_GROWTH) {
                SysMenuDrawTexturedRect(x + i * 16, y, 128, 48, 16, 16, 1, 0);
            } else {
                SysMenuDrawTexturedRect(x + i * 16, y, 112, 32, 16, 16, 1, 0);
            }
        }
    }
    setRECT(&rect, x - 2, y, 128, 11);
    SysMenuDrawScrollbarTrack(&rect);
    SysMenuSetDrawMode(0, 1, 0x1F, NULL);
}

// Counts the materia of one kind in the inventory.
static s32 ShopCountOwnedMateria(s32 id) {
    s32 count;
    s32 i;

    if (id == MATERIA_NONE) {
        return 0;
    }
    for (i = 0, count = 0; i < MAX_MATERIA_COUNT; i++) {
        if (MATERIA_ID(Savemap.materia[i]) == id) {
            count++;
        }
    }
    return count;
}

static void ShopOpen(s32 shopId) {
    g_MenuDrawModePerString = 0;
    g_ShopId = shopId;
    g_ShopMessageSet = g_Shops[shopId].messageSet;
    g_ShopTitleId = g_Shops[shopId].title;
    g_ShopFlag = 0;
}

// A materia sells for its AP, a mastered one for a multiple of its price.
static s32 ShopGetMateriaSellPrice(u32 materia) {
    s32 price;

    if (materia == MATERIA_EMPTY) {
        return 0;
    }
    price = g_ShopPrices->materia[MATERIA_ID(materia)];
    if (price == 1) {
        return 1;
    }
    materia = MATERIA_AP(materia);
    if (materia == MATERIA_AP_MASTER) {
        materia = price * SHOP_MASTER_PRICE_RATE;
    }
    return materia;
}

// What the materia will sell for once it is mastered.
static s32 ShopGetMateriaMasterPrice(u32 materia) {
    s32 price;

    if (materia == MATERIA_EMPTY) {
        return 0;
    }
    price = g_ShopPrices->materia[MATERIA_ID(materia)];
    if (price == 1) {
        return 1;
    }
    return price * SHOP_MASTER_PRICE_RATE;
}

static void ShopDrawTitle(void) {
    s32 offset;
    MenuRect* window;

    SysMenuDebugMark(0x80);
    offset = SysGetSingleStringWidth(g_ShopTitles[g_ShopTitleId]);
    window = &g_ShopWindows[15];
    offset = offset / 2 - 59;
    SysMenuDrawString(window->x - offset, 11, g_ShopTitles[g_ShopTitleId], TEXT_WHITE);
    SysMenuDrawWindow(window);
}

// Draws the portraits of all characters, the party members in a pulsing frame,
// and how attack and defense of those who can use the chosen goods would change.
static void ShopDrawPartyComparison(s32 frame) {
    RECT rect;
    s32 i;
    s32 x;
    s32 y;
    s32 color;
    s32 newAttack;
    s32 oldAttack;
    s32 newDefense;
    s32 oldDefense;
    s32 size;
    s16 type;
    s32 id;

    for (i = 0; i < NUM_PARTY; i++) {
        id = Savemap.partyID[i];
        if (id != CHAR_EMPTY) {
            x = (id % 3) * 114 + 14;
            y = (id / 3) * 25 + 145;
            color = frame & 0x7F;
            if (color >= 0x40) {
                color = 0x7F - color;
            }
            MENU_OutlineRect(x, y, 24, 24, color * 4);
        }
    }
    SysMenuSetMaxStringLength(2);
    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            x = (i % 3) * 114 + 14;
            y = (i / 3) * 25 + 145;
            SysMenuDrawAvatar2(x, y, 24, 24, i < 5 ? 0 : 48, (i % 5) * 48, 48, 48, i, 0);
            rect.x = 0;
            rect.y = 0;
            size = 256;
            rect.w = size;
            rect.h = size;
            SysMenuSetDrawMode(0, 1, 0x3F, &rect);
            newAttack = g_WeaponTable[Savemap.party[i].weapon].attack;
            newDefense = g_ArmorTable[Savemap.party[i].armor].defense;
            type = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].type;
            oldAttack = newAttack;
            oldDefense = newDefense;
            id = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].id;
            switch (type) {
            case SHOP_ENTRY_ITEM:
                if (id < INV_TYPE_WEAPON_START) {
                    continue;
                }
                if (id < INV_TYPE_WEAPON_END) {
                    if (!((g_WeaponTable[id - INV_TYPE_WEAPON_START].equipMask >> i) & 1)) {
                        continue;
                    }
                    newAttack = g_WeaponTable[id - INV_TYPE_WEAPON_START].attack;
                } else if (id < INV_TYPE_ARMOR_END) {
                    if (!((g_ArmorTable[id - INV_TYPE_ARMOR_START].equipMask >> i) & 1)) {
                        continue;
                    }
                    newDefense = g_ArmorTable[id - INV_TYPE_ARMOR_START].defense;
                } else if (id < INV_TYPE_ACCESSORY_END) {
                    continue;
                }
                break;
            case SHOP_ENTRY_MATERIA:
                continue;
            case SHOP_ENTRY_NONE:
                continue;
            }
            if (oldAttack < newAttack) {
                color = TEXT_YELLOW;
            } else if (newAttack < oldAttack) {
                color = TEXT_RED;
            } else {
                color = TEXT_WHITE;
            }
            SysMenuDraw8widthFont(x + 29, y + 4, g_ShopStatLabels[0], TEXT_CYAN);
            SysMenuDrawDigitsWithoutLeadingZeroes(x + 48, y + 4, oldAttack, 3, TEXT_WHITE);
            SysMenuDrawSingleFontLetter(x + 69, y + 4, FONT_ARROW, TEXT_CYAN);
            SysMenuDrawDigitsWithoutLeadingZeroes(x + 77, y + 4, newAttack, 3, color);
            if (oldDefense < newDefense) {
                color = TEXT_YELLOW;
            } else if (newDefense < oldDefense) {
                color = TEXT_RED;
            } else {
                color = TEXT_WHITE;
            }
            SysMenuDraw8widthFont(x + 29, y + 16, g_ShopStatLabels[1], TEXT_CYAN);
            SysMenuDrawDigitsWithoutLeadingZeroes(x + 48, y + 16, oldDefense, 3, TEXT_WHITE);
            SysMenuDrawSingleFontLetter(x + 69, y + 16, FONT_ARROW, TEXT_CYAN);
            SysMenuDrawDigitsWithoutLeadingZeroes(x + 77, y + 16, newDefense, 3, color);
            setRECT(&rect, 0, 0, size = 256, size);
            SysMenuSetDrawMode(0, 1, 0x3F, &rect);
        }
    }
    SysMenuSetMaxStringLength(0x80);
}

// How many of the chosen goods are in the inventory.
static s32 ShopCountOwned(void) {
    s32 row = CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY]);
    s32 type = g_Shops[g_ShopId].entries[row].type;
    s32 id = g_Shops[g_ShopId].entries[row].id;
    s32 count;

    switch (type) {
    case SHOP_ENTRY_ITEM:
        count = (u16)SysMenuSearchItem(id);
        if (count == INV_EMPTY) {
            count = 0;
        } else {
            count = INV_COUNT(count);
        }
        break;
    case SHOP_ENTRY_MATERIA:
        count = ShopCountOwnedMateria(MATERIA_ID(id));
        break;
    case SHOP_ENTRY_NONE:
        count = 0;
        break;
    }
    return count;
}

// Counts the materia of one kind in the weapons and armor of all characters.
static s32 ShopCountEquippedMateria(s32 id) {
    s32 count = 0;
    s32 i;
    s32 j;
    u8 materiaId;
    u16 available;

    if (id == MATERIA_NONE) {
        return 0;
    }
    available = Savemap.phs_visibility_mask;
    materiaId = id;
    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((available >> i) & 1) {
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if ((u8)Savemap.party[i].materia_weapon[j] == materiaId) {
                    count++;
                }
            }
            for (j = 0; j < NUM_MATERIA_ROW; j++) {
                if ((u8)Savemap.party[i].materia_armor[j] == materiaId) {
                    count++;
                }
            }
        }
    }
    return count;
}

// How many characters wear the chosen goods or carry them in a materia slot.
static s32 ShopCountEquipped(void) {
    s32 count = 0;
    s32 i;
    s32 j;
    s32 type;
    s32 id;
    u8 materiaId;
    u16 available;

    available = Savemap.phs_visibility_mask;
    id = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].id;
    materiaId = id;
    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((available >> i) & 1) {
            type = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].type;
            switch (type) {
            case SHOP_ENTRY_ITEM:
                if (id >= INV_TYPE_WEAPON_START) {
                    if (id < INV_TYPE_WEAPON_END) {
                        if (Savemap.party[i].weapon + INV_TYPE_WEAPON_START == id) {
                            count++;
                        }
                    } else if (id < INV_TYPE_ARMOR_END) {
                        if (Savemap.party[i].armor + INV_TYPE_ARMOR_START == id) {
                            count++;
                        }
                    } else if (id < INV_TYPE_ACCESSORY_END) {
                        if (Savemap.party[i].accessory + INV_TYPE_ACCESSORY_START == id) {
                            count++;
                        }
                    }
                }
                break;
            case SHOP_ENTRY_MATERIA:
                for (j = 0; j < NUM_MATERIA_ROW; j++) {
                    if ((u8)Savemap.party[i].materia_weapon[j] == materiaId) {
                        count++;
                    }
                }
                for (j = 0; j < NUM_MATERIA_ROW; j++) {
                    if ((u8)Savemap.party[i].materia_armor[j] == materiaId) {
                        count++;
                    }
                }
                break;
            case SHOP_ENTRY_NONE:
                break;
            }
        }
    }
    return count;
}

// How many characters wear an item. Accessories are compared with the armor
// slot by mistake, so they always count wrong.
static s32 ShopCountEquippedItem(s32 itemId) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            if (itemId >= INV_TYPE_WEAPON_START) {
                if (itemId < INV_TYPE_WEAPON_END) {
                    if (Savemap.party[i].weapon + INV_TYPE_WEAPON_START == itemId) {
                        count++;
                    }
                } else if (itemId < INV_TYPE_ARMOR_END) {
                    if (Savemap.party[i].armor + INV_TYPE_ARMOR_START == itemId) {
                        count++;
                    }
                } else if (itemId < INV_TYPE_ACCESSORY_END) {
                    if (Savemap.party[i].armor + INV_TYPE_ACCESSORY_START == itemId) {
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

static void ShopInit(void) {
    s32 unused[2];

    g_ShopPrices = &g_ShopPriceTable;
    SysMenuSetCursorMovement(&g_ShopMenuTables[SHOP_STATE_COMMAND], 0, 0, 3, 1, 0, 0, 3, 1, 0, 0, 1, 0, 0);
    SysMenuSetCursorMovement(&g_ShopMenuTables[SHOP_STATE_SELL_ITEM], 0, 0, 2, 10, 0, 0, 2, MAX_INVENTORY_COUNT / 2, 0,
                             0, 2, 0, 0);
    SysMenuSetCursorMovement(&g_ShopMenuTables[SHOP_STATE_SELL_MATERIA], 0, 0, 1, 10, 0, 0, 1, MAX_MATERIA_COUNT, 0, 0,
                             0, 0, 0);
    SysMenuStoreCharacterClutToRam(g_ShopClutBackup);
    DrawSync(0);
    SysMenuStoreAvatarVram(g_ShopAvatarVramBackup);
    DrawSync(0);
    SysMenuStoreFontVram(g_ShopFontVramBackup);
    DrawSync(0);
    SysMenuLoadAvatars();
    g_ShopState = SHOP_STATE_COMMAND;
}

// How many more of the chosen goods the party can carry.
static s32 ShopGetBuyLimit(void) {
    s32 equipped = ShopCountEquipped();

    return MAX_INVENTORY_STACK - ShopCountOwned() - equipped;
}

static s32 ShopHasFreeMateriaSlot(void) {
    s32 found = 0;
    s32 i;

    for (i = 0; i < MAX_MATERIA_COUNT; i++) {
        if (Savemap.materia[i] == MATERIA_EMPTY) {
            found = 1;
        }
    }
    return found;
}

static inline s32 ShopAdd(s32 a, s32 b) { return a + b; }

static s32 ShopUpdate(s32 frame) {
    MenuRect gearWindow;
    RECT rect;
    u8 unused[256];
    s32 i, j, k, off, top, row, id, owned, equipped, rows, x, y, color, type, growth, count;
    const char* name;

    if (g_ShopFadeState == SHOP_FADE_IN) {
        if (ShopDoFade(-10) == 0) {
            g_ShopFadeState = SHOP_FADE_ACTIVE;
        }
    } else if (g_ShopFadeState == SHOP_FADE_OUT) {
        if (ShopDoFade(10) == 255) {
            g_ShopFadeState = SHOP_FADE_DONE;
        }
    }
    g_MateriaInfo = g_ShopMateriaInfo = g_ShopMateriaInfoBuffer;
    ShopDrawTitle();
    switch (g_ShopState) {
    case SHOP_STATE_SELL:
        SysMenuDebugMark(0x80);
        SysMenuDrawCursor(g_ShopWindows[10].x + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL].column * 48, 6) - 19,
                          g_ShopWindows[10].y + 8);
        SysMenuDrawString(g_ShopWindows[10].x + 12, g_ShopWindows[10].y + 6, g_ShopText[SHOP_TEXT_SELL_KIND],
                          TEXT_WHITE);
        SysMenuDrawWindow(&g_ShopWindows[10]);
        if (frame & 2) {
            SysMenuDrawCursor(g_ShopWindows[7].x + g_ShopMenuTables[SHOP_STATE_COMMAND].column * 30 - 19,
                              g_ShopWindows[7].y + 8);
        }
        SysMenuDrawString(g_ShopWindows[7].x + 8, g_ShopWindows[7].y + 6, g_ShopText[SHOP_TEXT_COMMANDS], TEXT_WHITE);
        SysMenuDrawWindow(&g_ShopWindows[7]);
        SysMenuDrawWindow(&g_ShopWindows[8]);
        SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_SELL], TEXT_WHITE);
        break;
    case SHOP_STATE_COMMAND:
        SysMenuDebugMark(0x80);
        SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_WELCOME], TEXT_WHITE);
        SysMenuDrawCursor(g_ShopWindows[7].x + g_ShopMenuTables[SHOP_STATE_COMMAND].column * 30 - 19,
                          g_ShopWindows[7].y + 8);
        SysMenuDrawString(g_ShopWindows[7].x + 8, g_ShopWindows[7].y + 6, g_ShopText[SHOP_TEXT_COMMANDS], TEXT_WHITE);
        SysMenuDrawWindow(&g_ShopWindows[7]);
        break;
    case SHOP_STATE_SELL_MATERIA:
        owned =
            ShopCountOwnedMateria(MATERIA_ID(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]));
        equipped = ShopCountEquippedMateria(
            MATERIA_ID(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]));
        SysMenuDrawCursor(208, g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].row * 12 + 100);
        SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_SELL], TEXT_WHITE);
        if (Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])] != MATERIA_EMPTY) {
            SysMenuDrawString(
                16, g_ShopWindows[12].y + 6,
                SysKernGetString(KERNEL_TEXT_MATERIA,
                                 MATERIA_ID(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]),
                                 KERNEL_DESCRIPTION),
                TEXT_WHITE);
        }
        SysMenuDebugMark(10);
        g_MateriaInfoMode = 1;
        SysParseMateriaEquip(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]);
        ShopDrawMateriaInfo(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])], frame,
                            &g_ShopDrawEnv[g_ShopBuffer]);
        setRECT(&rect, 0, 5, 364, 219);
        SysMenuSetDrawenv(&g_ShopDrawEnv[g_ShopBuffer], &rect);
        rows = 10;
        if (g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].scrolling != 0) {
            rows = 11;
        }
        for (i = 0; i < rows; i++) {
            if (Savemap.materia[i + g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].rowOffset] != MATERIA_EMPTY) {
                name = SysGetMateriaName(
                    MATERIA_ID(Savemap.materia[i + g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].rowOffset]));
                SysMenuDrawString(246, i * 12 + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].scrollAnimY * 3, 98),
                                  name, TEXT_WHITE);
            }
        }
        g_ShopScrollbar.visibleRows = 10;
        g_ShopScrollbar.totalRows = 200;
        g_ShopScrollbar.topRow = g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].rowOffset;
        g_ShopScrollbar.track.x = 352;
        g_ShopScrollbar.track.y = 97;
        g_ShopScrollbar.track.w = 10;
        g_ShopScrollbar.track.h = 121;
        SysMenuDrawScrollbar(&g_ShopScrollbar);
        for (i = 0; i < rows; i++) {
            color = SysMenuGetMateriaColorByType(
                MATERIA_ID(Savemap.materia[i + g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].rowOffset]));
            if (Savemap.materia[i + g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].rowOffset] != MATERIA_EMPTY) {
                SysMenuDrawTexturedRect(232,
                                        i * 12 + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].scrollAnimY * 3, 98),
                                        128, 32, 16, 16, color, 0);
            }
        }
        setRECT(&rect, 0, 97, 364, 121);
        SysMenuSetDrawenv(&g_ShopDrawEnv[g_ShopBuffer], &rect);
        SysMenuDraw8widthFont(g_ShopWindows[6].x - 38, g_ShopWindows[6].y - 4, g_ShopText[SHOP_TEXT_GIL_AFTER],
                              TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(
            g_ShopWindows[6].x + 35, g_ShopWindows[6].y - 4,
            ShopGetMateriaSellPrice(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]) +
                Savemap.gil,
            10, TEXT_WHITE);
        SysMenuDraw8widthFont(18, g_ShopWindows[6].y - 1, g_ShopText[SHOP_TEXT_MASTER_PRICE], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(
            124, g_ShopWindows[6].y - 1,
            ShopGetMateriaMasterPrice(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]), 10,
            TEXT_WHITE);
        SysMenuDraw8widthFont(18, g_ShopWindows[6].y - 13, g_ShopText[SHOP_TEXT_PRICE], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(
            124, g_ShopWindows[6].y - 13,
            ShopGetMateriaSellPrice(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]), 10,
            TEXT_WHITE);
        SysMenuDraw8widthFont(g_ShopWindows[6].x + 18, g_ShopWindows[6].y + 11, g_ShopText[SHOP_TEXT_GIL], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(g_ShopWindows[6].x + 35, g_ShopWindows[6].y + 11, Savemap.gil, 10,
                                              TEXT_WHITE);
        SysMenuDraw8widthFont(18, g_ShopWindows[6].y + 11, g_ShopText[SHOP_TEXT_OWNED], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(35, g_ShopWindows[6].y + 11, owned, 8, TEXT_WHITE);
        SysMenuDraw8widthFont(113, g_ShopWindows[6].y + 11, g_ShopText[SHOP_TEXT_EQUIPPED], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(138, g_ShopWindows[6].y + 11, equipped, 8, TEXT_WHITE);
        setRECT(&rect, 0, 0, 255, 255);
        SysMenuSetDrawMode(0, 1, 0x3F, &rect);
        SysMenuDrawWindow(&g_ShopWindows[11]);
        SysMenuDrawWindow(&g_ShopWindows[12]);
        SysMenuDrawWindow(&g_ShopWindows[13]);
        SysMenuDrawWindow(&g_ShopWindows[14]);
        break;
    case SHOP_STATE_BUY_QUANTITY:
        id = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].id;
        g_ShopWindows[9].y = g_ShopWindows[2].y + ShopAdd(g_ShopMenuTables[SHOP_STATE_BUY].row * 16, 6);
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetWindowRect(&gearWindow, g_ShopWindows[9].x + ShopAdd(g_ShopWindows[9].w, -230),
                             g_ShopWindows[9].y + g_ShopWindows[9].h - 3, 230, 48);
        SysMenuDrawDigitsWithoutLeadingZeroes(g_ShopWindows[9].x + 40, g_ShopWindows[9].y + 10, g_ShopQuantity, 10,
                                              TEXT_WHITE);
        SysMenuDrawDigitsWithoutLeadingZeroes(g_ShopWindows[9].x + 40, g_ShopWindows[9].y + 23,
                                              g_ShopPrices->item[INV_ID(id)] * g_ShopQuantity, 10, TEXT_WHITE);
        SysMenuDraw8widthFont(g_ShopWindows[9].x + 6, g_ShopWindows[9].y + 10, g_ShopText[SHOP_TEXT_QUANTITY],
                              TEXT_CYAN);
        SysMenuDraw8widthFont(g_ShopWindows[9].x + 6, g_ShopWindows[9].y + 23, g_ShopText[SHOP_TEXT_TOTAL], TEXT_CYAN);
        SysMenuSetDrawMode(0, 1, 0x3F, &rect);
        SysMenuDrawWindow(&g_ShopWindows[9]);
        if (id >= INV_TYPE_WEAPON_START && id < INV_TYPE_WEAPON_END) {
            type = SHOP_GEAR_WEAPON;
        } else if (id >= INV_TYPE_ARMOR_START && id < INV_TYPE_ARMOR_END) {
            type = SHOP_GEAR_ARMOR;
        } else {
            type = SHOP_GEAR_NONE;
        }
        if (type != SHOP_GEAR_NONE) {
            SysMenuDrawString(gearWindow.x + 16, gearWindow.y + 9,
                              SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_SLOTS, KERNEL_NAME), TEXT_CYAN);
            SysMenuDrawString(gearWindow.x + 16, gearWindow.y + 29,
                              SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_GROWTH, KERNEL_NAME), TEXT_CYAN);
            switch (type) {
            case SHOP_GEAR_WEAPON:
                ShopDrawMateriaSlots(gearWindow.x + 92, gearWindow.y + 9,
                                     g_WeaponTable[id - INV_TYPE_WEAPON_START].materiaSlot);
                growth = g_WeaponTable[id - INV_TYPE_WEAPON_START].materiaGrowth;
                break;
            case SHOP_GEAR_ARMOR:
                ShopDrawMateriaSlots(gearWindow.x + 92, gearWindow.y + 9,
                                     g_ArmorTable[id - INV_TYPE_ARMOR_START].materiaSlot);
                growth = g_ArmorTable[id - INV_TYPE_ARMOR_START].materiaGrowth;
                break;
            }
            if (growth >= 4) {
                growth = 4;
            } else if (growth < 0) {
                growth = 4;
            }
            x = SysGetSingleStringWidth(g_ShopEquipText[EQUIP_TEXT_GROWTH + growth]);
            SysMenuDrawString(gearWindow.x - ShopAdd(x / 2, -146), gearWindow.y + 29,
                              g_ShopEquipText[EQUIP_TEXT_GROWTH + growth], TEXT_WHITE);
            SysMenuSetDrawMode(0, 1, 0x3F, &rect);
            SysMenuDrawWindow(&gearWindow);
        }
    case SHOP_STATE_BUY:
        SysMenuDebugMark(0x80);
        owned = ShopCountOwned();
        equipped = ShopCountEquipped();
        switch (g_ShopState) {
        case SHOP_STATE_BUY:
            SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_BUY], TEXT_WHITE);
            break;
        case SHOP_STATE_BUY_QUANTITY:
            SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_BUY_QUANTITY], TEXT_WHITE);
            break;
        }
        SysMenuDraw8widthFont(g_ShopWindows[6].x + 18, g_ShopWindows[6].y + 10, g_ShopText[SHOP_TEXT_GIL], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(g_ShopWindows[6].x + 35, g_ShopWindows[6].y + 22, Savemap.gil, 10,
                                              TEXT_WHITE);
        SysMenuDraw8widthFont(g_ShopWindows[6].x + 18, g_ShopWindows[6].y + 44, g_ShopText[SHOP_TEXT_OWNED], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(g_ShopWindows[6].x + 35, g_ShopWindows[6].y + 56, owned, 10, TEXT_WHITE);
        SysMenuDraw8widthFont(g_ShopWindows[6].x + 18, g_ShopWindows[6].y + 68, g_ShopText[SHOP_TEXT_EQUIPPED],
                              TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(g_ShopWindows[6].x + 35, g_ShopWindows[6].y + 80, equipped, 10,
                                              TEXT_WHITE);
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, 0x3F, &rect);
        id = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].id;
        switch (g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].type) {
        case SHOP_ENTRY_ITEM:
            SysMenuDrawString(16, g_ShopWindows[1].y + 6, SysKernGetString(KERNEL_TEXT_ITEM, id, KERNEL_DESCRIPTION),
                              TEXT_WHITE);
            break;
        case SHOP_ENTRY_MATERIA:
            SysMenuDrawString(16, g_ShopWindows[1].y + 6,
                              SysKernGetString(KERNEL_TEXT_MATERIA, MATERIA_ID(id), KERNEL_DESCRIPTION), TEXT_WHITE);
            break;
        case SHOP_ENTRY_NONE:
            break;
        }
        setRECT(&rect, 0, 5, 364, 219);
        SysMenuSetDrawenv(&g_ShopDrawEnv[g_ShopBuffer], &rect);
        rows = 5;
        if (g_ShopMenuTables[SHOP_STATE_BUY].scrolling != 0) {
            rows = 6;
        }
        for (k = 0; k < rows; k++) {
            if (k + g_ShopMenuTables[SHOP_STATE_BUY].rowOffset >= g_Shops[g_ShopId].count) {
                break;
            }
            id = g_Shops[g_ShopId].entries[k + g_ShopMenuTables[SHOP_STATE_BUY].rowOffset].id;
            top = g_ShopMenuTables[SHOP_STATE_BUY].scrollAnimY * 4 + g_ShopWindows[2].y;
            off = k * 16 + 8;
            y = top + off;
            switch (g_Shops[g_ShopId].entries[k + g_ShopMenuTables[SHOP_STATE_BUY].rowOffset].type) {
            case SHOP_ENTRY_ITEM:
                SysMenuDrawString(44, y, SysKernGetString(KERNEL_TEXT_ITEM, id, KERNEL_NAME), TEXT_WHITE);
                ShopDrawItemIcon(26, y - 3, id, 0);
                SysMenuDrawDigitsWithoutLeadingZeroes(156, y, g_ShopPrices->item[INV_ID(id)], 10, TEXT_WHITE);
                break;
            case SHOP_ENTRY_MATERIA:
                SysMenuDrawString(40, y, SysKernGetString(KERNEL_TEXT_MATERIA, MATERIA_ID(id), KERNEL_NAME),
                                  TEXT_WHITE);
                SysMenuDrawTexturedRect(26, y, 128, 32, 16, 16, SysMenuGetMateriaColorByType(MATERIA_ID(id)), 0);
                SysMenuDrawDigitsWithoutLeadingZeroes(156, y, g_ShopPrices->materia[MATERIA_ID(id)], 10, TEXT_WHITE);
                break;
            case SHOP_ENTRY_NONE:
                break;
            }
            setRECT(&rect, 0, 0, 256, 256);
            SysMenuSetDrawMode(0, 1, 0x3F, &rect);
        }
        if (g_Shops[g_ShopId].count >= 6) {
            g_ShopScrollbar.visibleRows = 5;
            g_ShopScrollbar.totalRows = g_Shops[g_ShopId].count;
            g_ShopScrollbar.topRow = g_ShopMenuTables[SHOP_STATE_BUY].rowOffset;
            g_ShopScrollbar.track.x = g_ShopWindows[2].x + g_ShopWindows[2].w - 13;
            g_ShopScrollbar.track.y = g_ShopWindows[2].y + 3;
            g_ShopScrollbar.track.w = 10;
            g_ShopScrollbar.track.h = g_ShopWindows[2].h - 6;
            SysMenuDrawScrollbar(&g_ShopScrollbar);
        }
        setRECT(&rect, g_ShopWindows[2].x, g_ShopWindows[2].y + 4, g_ShopWindows[2].w, g_ShopWindows[2].h - 7);
        SysMenuSetDrawenv(&g_ShopDrawEnv[g_ShopBuffer], &rect);
        if (g_ShopState != SHOP_STATE_BUY_QUANTITY || (frame & 2)) {
            SysMenuDrawCursor(0, g_ShopWindows[2].y + ShopAdd(g_ShopMenuTables[SHOP_STATE_BUY].row * 16, 11));
        }
        ShopDrawPartyComparison(frame);
        SysMenuDrawWindow(&g_ShopWindows[1]);
        SysMenuDrawWindow(&g_ShopWindows[3]);
        SysMenuDrawWindow(&g_ShopWindows[6]);
        SysMenuDrawWindow(&g_ShopWindows[2]);
        break;
    case SHOP_STATE_SELL_QUANTITY:
        if (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column == 0) {
            x = g_ShopPanelSlide * 36 + 182;
        } else {
            x = -(g_ShopPanelSlide * 36);
        }
        owned = INV_COUNT(Savemap.inventory[g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column +
                                            g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 2 +
                                            g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset * 2]);
        equipped =
            ShopCountEquippedItem(INV_ID(Savemap.inventory[g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column +
                                                           g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 2 +
                                                           g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset * 2]));
        id = INV_ID(Savemap.inventory[g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column +
                                      g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 2 +
                                      g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset * 2]);
        SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_SELL_QUANTITY], TEXT_WHITE);
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 83, 60, g_ShopQuantity, 10, TEXT_WHITE);
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 83, 72, (g_ShopPrices->item[id] >> 1) * g_ShopQuantity, 10,
                                              TEXT_WHITE);
        SysMenuDraw8widthFont(x + 18, 60, g_ShopText[SHOP_TEXT_QUANTITY], TEXT_CYAN);
        SysMenuDraw8widthFont(x + 18, 72, g_ShopText[SHOP_TEXT_TOTAL], TEXT_CYAN);
        SysMenuDraw8widthFont(x + 18, 84, g_ShopText[SHOP_TEXT_GIL_AFTER], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 83, 96, Savemap.gil + (g_ShopPrices->item[id] >> 1) * g_ShopQuantity,
                                              10, TEXT_WHITE);
        SysMenuDraw8widthFont(x + 66, 135, g_ShopText[SHOP_TEXT_GIL], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 83, 147, Savemap.gil, 10, TEXT_WHITE);
        SysMenuDraw8widthFont(x + 66, 169, g_ShopText[SHOP_TEXT_OWNED], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 83, 181, owned, 10, TEXT_WHITE);
        SysMenuDraw8widthFont(x + 66, 193, g_ShopText[SHOP_TEXT_EQUIPPED], TEXT_CYAN);
        SysMenuDrawDigitsWithoutLeadingZeroes(x + 83, 205, equipped, 10, TEXT_WHITE);
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, 0x3F, &rect);
        SysMenuSetWindowRect(&gearWindow, x, 50, 170, 171);
        SysMenuDrawWindow(&gearWindow);
        if (g_ShopPanelSlide != 0) {
            g_ShopPanelSlide--;
        }
    case SHOP_STATE_SELL_ITEM:
        if (g_ShopState == SHOP_STATE_SELL_QUANTITY) {
            if (frame & 2) {
                SysMenuDrawCursor(g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column * 166 + 3,
                                  g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 16 + 60);
            }
        } else {
            SysMenuDrawString(12, 11, g_ShopMessages[g_ShopMessageSet][SHOP_MESSAGE_SELL], TEXT_WHITE);
            SysMenuDrawCursor(g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column * 166 + 3,
                              g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 16 + 60);
        }
        id = CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_ITEM]) * 2 + g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column;
        if (Savemap.inventory[id] != INV_EMPTY) {
            SysMenuDrawString(16, 35,
                              SysKernGetString(KERNEL_TEXT_ITEM, INV_ID(Savemap.inventory[id]), KERNEL_DESCRIPTION),
                              TEXT_WHITE);
        }
        setRECT(&rect, 0, 5, 364, 219);
        SysMenuSetDrawenv(&g_ShopDrawEnv[g_ShopBuffer], &rect);
        g_ShopScrollbar.visibleRows = 10;
        g_ShopScrollbar.totalRows = 160;
        g_ShopScrollbar.topRow = g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset;
        g_ShopScrollbar.track.x = 352;
        g_ShopScrollbar.track.y = 53;
        g_ShopScrollbar.track.w = 10;
        g_ShopScrollbar.track.h = 165;
        SysMenuDrawScrollbar(&g_ShopScrollbar);
        SysMenuDebugMark(9);
        rows = 11;
        if (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].scrolling == 0) {
            rows = 10;
        }
        for (j = 0; j < rows; j++) {
            i = 0;
            row = j * 16;
            x = (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset + j) * 2;
            do {
                if (Savemap.inventory[x + i] != INV_EMPTY) {
                    id = INV_ID(Savemap.inventory[x + i]);
                    color = (SysMenuGetInventoryRestrictionMask(id) & ITEM_RESTRICT_SELL) == 0 ? TEXT_WHITE : TEXT_GREY;
                    name = SysKernGetString(KERNEL_TEXT_ITEM, id, KERNEL_NAME);
                    SysMenuDrawString(i * 166 + 48,
                                      row + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL_ITEM].scrollAnimY * 4, 58), name,
                                      color);
                }
                i++;
            } while (i < 2);
        }
        for (j = 0; j < rows; j++) {
            x = (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset + j) * 2;
            for (i = 0; i < 2; i++) {
                if (Savemap.inventory[x + i] != INV_EMPTY) {
                    id = INV_ID(Savemap.inventory[x + i]);
                    count = INV_COUNT(Savemap.inventory[x + i]);
                    color = (SysMenuGetInventoryRestrictionMask(id) & ITEM_RESTRICT_SELL) == 0 ? TEXT_WHITE : TEXT_GREY;
                    ShopDrawItemIcon(i * 166 + 30,
                                     j * 16 + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL_ITEM].scrollAnimY * 4, 56), id,
                                     0);
                    SysMenuDrawSingleFontLetter(
                        i * 166 + 141, j * 16 + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL_ITEM].scrollAnimY * 4, 60),
                        FONT_TIMES, color);
                    SysMenuDrawDigitsWithoutLeadingZeroes(
                        i * 166 + 142, j * 16 + ShopAdd(g_ShopMenuTables[SHOP_STATE_SELL_ITEM].scrollAnimY * 4, 59),
                        count, 3, color);
                }
            }
        }
        setRECT(&rect, 0, 53, 364, 165);
        SysMenuSetDrawenv(&g_ShopDrawEnv[g_ShopBuffer], &rect);
        SysMenuDrawWindow(&g_ShopWindows[1]);
        SysMenuDrawWindow(&g_ShopWindows[8]);
        break;
    }
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x3F, &rect);
    SysMenuDrawWindow(&g_ShopWindows[0]);
    if (g_ShopFadeState != SHOP_FADE_ACTIVE) {
        return;
    }
    SysMenuHandleButtons(&g_ShopMenuTables[g_ShopState]);
    switch (g_ShopState) {
    case SHOP_STATE_COMMAND:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            switch (g_ShopMenuTables[SHOP_STATE_COMMAND].column) {
            case SHOP_COMMAND_BUY:
                ShopPlaySfx(SFX_MENU_CURSOR_MOVE);
                i = 5;
                if (g_Shops[g_ShopId].count < 6) {
                    i = g_Shops[g_ShopId].count;
                }
                SysMenuSetCursorMovement(&g_ShopMenuTables[SHOP_STATE_BUY], 0, 0, 1, i, 0, 0, 1,
                                         g_Shops[g_ShopId].count, 0, 0, 0, 0, 0);
                g_ShopState = SHOP_STATE_BUY;
                break;
            case SHOP_COMMAND_SELL:
                SysMenuSetCursorMovement(&g_ShopMenuTables[SHOP_STATE_SELL], 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 1, 0, 0);
                g_ShopState = SHOP_STATE_SELL;
                break;
            case SHOP_COMMAND_EXIT:
                ShopPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_ShopFadeState = SHOP_FADE_DONE;
                break;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            g_ShopFadeState = SHOP_FADE_OUT;
            ShopPlaySfx(SFX_MENU_BACK);
        }
        break;
    case SHOP_STATE_BUY:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            id = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].id;
            switch (g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].type) {
            case SHOP_ENTRY_ITEM:
                if (g_ShopPrices->item[id] <= Savemap.gil && ShopGetBuyLimit() > 0) {
                    ShopPlaySfx(SFX_MENU_CURSOR_MOVE);
                    g_ShopState = SHOP_STATE_BUY_QUANTITY;
                    g_ShopQuantity = 1;
                } else {
                    ShopPlaySfx(SFX_MENU_BAD);
                }
                break;
            case SHOP_ENTRY_MATERIA:
                id = MATERIA_ID(id);
                if (g_ShopPrices->materia[id] <= Savemap.gil && ShopHasFreeMateriaSlot()) {
                    SysMenuAddMateria(id);
                    Savemap.gil -= g_ShopPrices->materia[id];
                    ShopPlaySfx(SFX_PURCHASE);
                } else {
                    ShopPlaySfx(SFX_MENU_BAD);
                }
                break;
            case SHOP_ENTRY_NONE:
                break;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            g_ShopState = SHOP_STATE_COMMAND;
            ShopPlaySfx(SFX_MENU_BACK);
        }
        break;
    case SHOP_STATE_SELL_ITEM:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            id = Savemap.inventory[g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset * 2 +
                                   (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 2 +
                                    g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column)];
            if (id != INV_EMPTY && (SysMenuGetInventoryRestrictionMask(INV_ID(id)) & ITEM_RESTRICT_SELL) == 0) {
                ShopPlaySfx(SFX_MENU_CURSOR_MOVE);
                g_ShopPanelSlide = 10;
                g_ShopQuantity = 1;
                g_ShopState = SHOP_STATE_SELL_QUANTITY;
            } else {
                ShopPlaySfx(SFX_MENU_BAD);
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            g_ShopState = SHOP_STATE_SELL;
            ShopPlaySfx(SFX_MENU_BACK);
        }
        break;
    case SHOP_STATE_SELL_MATERIA:
        if (g_ShopMenuTables[SHOP_STATE_SELL_MATERIA].scrolling == 0) {
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                if (Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])] != MATERIA_EMPTY) {
                    ShopPlaySfx(SFX_PURCHASE);
                    Savemap.gil +=
                        ShopGetMateriaSellPrice(Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])]);
                    Savemap.materia[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_SELL_MATERIA])] = MATERIA_EMPTY;
                } else {
                    ShopPlaySfx(SFX_MENU_BAD);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                g_ShopState = SHOP_STATE_SELL;
                ShopPlaySfx(SFX_MENU_BACK);
            }
        }
        break;
    case SHOP_STATE_BUY_QUANTITY:
        id = g_Shops[g_ShopId].entries[CURSOR_ROW(g_ShopMenuTables[SHOP_STATE_BUY])].id;
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            SystemMenuRemovePartyGold(g_ShopPrices->item[id] * g_ShopQuantity);
            ShopPlaySfx(SFX_PURCHASE);
            SysMenuAddItem(id | INV_STACK(g_ShopQuantity));
            g_ShopState = SHOP_STATE_BUY;
        } else if ((g_Pad0KeysRepeat & PAD_RIGHT) && g_ShopQuantity < ShopGetBuyLimit()) {
            if (Savemap.gil >= g_ShopPrices->item[id] * (g_ShopQuantity + 1)) {
                g_ShopQuantity++;
            }
        } else if ((g_Pad0KeysRepeat & PAD_UP) && g_ShopQuantity + 10 < ShopGetBuyLimit()) {
            if (Savemap.gil >= g_ShopPrices->item[id] * (g_ShopQuantity + 10)) {
                g_ShopQuantity += 10;
            }
        } else if (g_Pad0KeysRepeat & PAD_LEFT) {
            g_ShopQuantity--;
            if (g_ShopQuantity <= 0) {
                g_ShopQuantity = 1;
            }
        } else if (g_Pad0KeysRepeat & PAD_DOWN) {
            g_ShopQuantity -= 10;
            if (g_ShopQuantity <= 0) {
                g_ShopQuantity = 1;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            g_ShopState = SHOP_STATE_BUY;
            ShopPlaySfx(SFX_MENU_BACK);
        }
        break;
    case SHOP_STATE_SELL_QUANTITY:
        if (g_ShopPanelSlide == 0) {
            count = INV_COUNT(Savemap.inventory[g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset * 2 +
                                                (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 2 +
                                                 g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column)]);
            id = INV_ID(Savemap.inventory[g_ShopMenuTables[SHOP_STATE_SELL_ITEM].rowOffset * 2 +
                                          (g_ShopMenuTables[SHOP_STATE_SELL_ITEM].row * 2 +
                                           g_ShopMenuTables[SHOP_STATE_SELL_ITEM].column)]);
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                SysMenuRemoveItem(id | INV_STACK(g_ShopQuantity));
                SystemMenuAddPartyGold((g_ShopPrices->item[id] >> 1) * g_ShopQuantity);
                ShopPlaySfx(SFX_PURCHASE);
                g_ShopState = SHOP_STATE_SELL_ITEM;
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                g_ShopState = SHOP_STATE_SELL_ITEM;
                ShopPlaySfx(SFX_MENU_BACK);
            } else if ((g_Pad0KeysRepeat & PAD_RIGHT) && g_ShopQuantity < count) {
                g_ShopQuantity++;
            } else if ((g_Pad0KeysRepeat & PAD_UP) && g_ShopQuantity + 10 < count) {
                g_ShopQuantity += 10;
            } else if (g_Pad0KeysRepeat & PAD_LEFT) {
                g_ShopQuantity--;
                if (g_ShopQuantity <= 0) {
                    g_ShopQuantity = 1;
                }
            } else if (g_Pad0KeysRepeat & PAD_DOWN) {
                g_ShopQuantity -= 10;
                if (g_ShopQuantity <= 0) {
                    g_ShopQuantity = 1;
                }
            }
        }
        break;
    case SHOP_STATE_SELL:
        if (g_Pad0KeysPressed & PAD_CIRCLE) {
            ShopPlaySfx(SFX_MENU_CURSOR_MOVE);
            if (g_ShopMenuTables[SHOP_STATE_SELL].column != 0) {
                SysMenuSetCursorMovement(&g_ShopMenuTables[SHOP_STATE_SELL_MATERIA], 0, 0, 1, 10, 0, 0, 1, 200, 0, 0, 0,
                                         0, 0);
                g_ShopState = SHOP_STATE_SELL_MATERIA;
            } else {
                g_ShopState = SHOP_STATE_SELL_ITEM;
            }
        } else if (g_Pad0KeysPressed & PAD_CROSS) {
            g_ShopState = SHOP_STATE_COMMAND;
            ShopPlaySfx(SFX_MENU_BACK);
        }
        break;
    }
}

static void ShopRestoreVram(void) {
    SysMenuLoadCharacterClutFromRam(g_ShopClutBackup);
    SysMenuRestoreAvatarVram(g_ShopAvatarVramBackup);
    SysMenuRestoreFontVram(g_ShopFontVramBackup);
    VSync(0);
    PutDispEnv(&g_ShopDispEnv[0]);
    PutDrawEnv(&g_ShopDrawEnv[1]);
}

void SHOPMENU_Main(s32 shopId) {
    s32 frame;

    SysMenuCreateDrawenvDispenv(g_ShopDrawEnv, g_ShopDispEnv);
    ShopOpen(shopId);
    g_ShopFadeState = SHOP_FADE_IN;
    ShopInit();
    frame = 0;
    g_ShopBuffer = 0;
    while (1) {
        InputUpdateKeyStates();
        SysMenuSetPoly(g_MenuPolyBuffers[g_ShopBuffer]);
        g_ShopOt = &g_ShopOtags[g_ShopBuffer];
        ClearOTag(g_ShopOt, 1);
        SysMenuSetOtag(g_ShopOt);
        ShopUpdate(frame);
        if (g_ShopFadeState == SHOP_FADE_DONE) {
            break;
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&g_ShopDispEnv[g_ShopBuffer]);
        PutDrawEnv(&g_ShopDrawEnv[g_ShopBuffer]);
        DrawOTag(g_ShopOt);
        g_ShopBuffer ^= 1;
        frame++;
    }
    ShopRestoreVram();
    VSync(0);
    PutDispEnv(&g_ShopDispEnv[1]);
    PutDrawEnv(&g_ShopDrawEnv[0]);
}
