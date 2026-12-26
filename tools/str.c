/*
 * str.c: turns _S("text") in the preprocessed C source into the bytes of the game's font.
 *
 *   str PREVIEWS < in.i > out.i
 *
 * _S("text")          {..., 0xFF}
 * _SL(len, "text")    the same, filled up with zeros to len bytes
 * _SF(len, "text")    the same, filled up with 0xFF
 *
 * ASCII characters are the half-width English font, Japanese and full-width ones the Japanese font.
 * \xNN stands for a byte nobody knows the glyph of. Other characters after a backslash are taken as they are.
 *
 *   str --cp932 < in.i > out.i
 *
 * Doubles the backslash that is the second byte of a Shift-JIS character, which cc1 would take for an escape.
 *
 * The _S, _SL and _SF notation is that of ff7-decomp's tools/str.c.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define END 0xFF
#define LINE_MAX_BYTES 0x4000

typedef struct {
    int first;         /* code of the first character */
    int page;          /* the byte before it, 0 if there is none */
    const char* chars; /* in code order */
} Range;

#define VOICED "バばビびブぶベべボぼガがギぎグぐゲげゴごザざジじズずゼぜゾぞダだヂぢヅづデでドどヴパぱピぴプぷペぺポぽ"
#define KANA \
    "ハはヒひフふヘへホほカかキきクくケけコこサさシしスすセせソそタたチちツつテてトとウうアあイいエえオお" \
    "ナなニにヌぬネねノのマまミみムむメめモもラらリりルるレれロろヤやユゆヨよワわンんヲをッっャゃュゅョょ"

/* The kanji pages up to 0xFC are in the order of g_ShiftJisTable in savemenu.c. */
static const Range previews[] = {
    {0x00, 0, VOICED "０１２３４５６７８９、。　" KANA
              "ァぁィぃゥぅェぇォぉ！？『』．＋ＡＢＣＤＥＦＧＨＩＪＫＬＭＮＯＰＱＲＳＴＵＶＷＸＹＺ・＊ー～…％／：＆【】♥→αβ「」（）－＝"},
    {0xB4, 0, "‘’"},
    {0xB4, 0, "❛❜"},
    /* The retail font for Latin text is Mac Roman, 32 lower like ASCII. */
    {0x60, 0, "ÄÅÇÉÑÖÜáàâäãåçéèêëíìîïñóòôöõúùûü"},
    {0x87, 0, "ß"},
    {0xA0, 0, "¿¡"},
    {0xB2, 0, "“”"},
    {0x00, 0xFA, "必殺技地獄火炎裁雷大怒斬鉄剣槍海衝聖審判転生改暗黒釜天崩壊零式自爆使放射臭息死宣告凶破晄撃画龍晴"
                 "点睛超究武神覇癒風邪気封印吹烙星守護命鼓動福音掌打水面蹴乱闘合体疾迅明鏡止抜山蓋世血祭鎧袖一触者"
                 "滅森羅万象装備器攻魔法召喚獣呼出持相手物確率弱投付与変化片方行決定分直前真似覚列後位置防御発回連"
                 "続敵全即効果尾毒消金針乙女興奮剤鎮静能薬英雄榴弾右腕砂時計糸戦惑草牙南極冷結晶電鳥角有害質爪光月"
                 "反巨目砲重力球空双野菜実兵単毛茶色髪"},
    {0x00, 0xFB, "安香花会員蜂蜜館下着入先不子供屋商品景交換階模型部離場所仲間無制限殿様秘氷河図何材料雪上進事古代"
                 "種鍵娘紙町住奥眠楽最初村雨釘陸吉揮叢雲軍異常通威父蛇矛青偃刀戟十字裏車円輪卍折鶴倶戴螺貝突銀玉正"
                 "宗具甲烈属性吸収半減土高級状態縁闇睡石徐々的指混呪開始歩復盗小治理同速遅逃去視複味沈黙還倍数瀕取"
                 "返人今差誰当拡散飛以外暴避振身中旋津波育機械擲炉新両本君洞内作警特殊板強穴隊族亡霊鎖足刃頭怪奇虫"
                 "跳侍左首潜長親衛塔宝条像忍謎般見報充填完了銃元経験値終獲得名悲蛙操成費背切替割"},
    {0x00, 0xFC, "由閉記憶選番街底忘都過艇路運搬船墓心港末宿西道艦家乗竜巻迷宮絶壁支社久件想秒予多落受組余系標起迫"
                 "日勝形引現解除磁互口廃棄汚染液活令副隠主斉登温泉百段熱走急降奪響嵐移危戻遠吠軟骨言葉震叫噴舞狩粉"
                 "失敗眼激盤逆鱗踏喰盾叩食凍退木吐線魅押潰曲翼教皇太陽界案挑援赤往殴意東北参知聞来仕別集信用思毎悪"
                 "枯考然張好伍早各独配腐話帰永救感故売浮市加流約宇礼束母男年待宙立残俺少精士私険関倒休我許郷助要問"
                 "係旧固荒稼良議導夢追説声任柱満未顔旅"},
    {0x45, 0xFD, "買"},
    {0x7C, 0xFD, "痛"},
    {0x05, 0xFE, "違"},
    {0x25, 0xFE, "簡"},
    {0xA5, 0xFE, "熟"},
    {0, 0, NULL},
};

/* An older font: no digits and no punctuation between the voiced and the plain kana. */
static const Range sampler[] = {
    {0x00, 0, VOICED KANA "ァーィ"},
    {0x9B, 0, "ゥ"},
    {0x9D, 0, "ェ"},
    {0x9F, 0, "ォ"},
    {0xB4, 0, "‘’"},
    {0xB4, 0, "❛❜"},
    {0x07, 0xF0, "魔法"},
    {0, 0, NULL},
};

static const Range* font = previews;

static int utf8_length(unsigned char ch) { return ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4; }

static int find(const char* ch, int length, int* page) {
    const Range* range;
    const char* p;
    int code;

    for (range = font; range->chars; range++) {
        for (p = range->chars, code = range->first; *p; p += utf8_length(*p), code++) {
            if (utf8_length(*p) == length && !strncmp(p, ch, length)) {
                *page = range->page;
                return code;
            }
        }
    }
    return -1;
}

static int emitted;

static void emit(FILE* out, int byte) { fprintf(out, emitted++ ? ", 0x%02X" : "0x%02X", byte); }

/* str is after the opening quote. Returns what follows the closing parenthesis. */
static const char* convert(FILE* out, int length, int fill, const char* str) {
    int code, page, size;

    emitted = 0;
    fputc('{', out);
    while (*str && *str != '"') {
        if (*str == '\\') {
            if (str[1] == 'x') {
                char hex[3] = {str[2], str[3], 0};
                emit(out, (int)strtol(hex, NULL, 16));
                str += 4;
            } else {
                emit(out, (unsigned char)str[1]);
                str += 2;
            }
            continue;
        }
        size = utf8_length(*str);
        if (size == 1) {
            emit(out, *str - ' ');
        } else {
            code = find(str, size, &page);
            if (code < 0) {
                fprintf(stderr, "str: the font has no %.*s\n", size, str);
                exit(1);
            }
            if (page) {
                emit(out, page);
            }
            emit(out, code);
        }
        str += size;
    }
    emit(out, END);
    while (emitted < length) {
        emit(out, fill);
    }
    fputc('}', out);
    str = strchr(str, ')');
    return str ? str + 1 : "";
}

static void rewrite_line(FILE* out, const char* line) {
    const char *begin, *next;
    char* end;
    int length, fill;

    while ((begin = strstr(line, "_S")) != NULL) {
        length = 0;
        fill = 0;
        next = NULL;
        if (!strncmp(begin, "_S(\"", 4)) {
            next = begin + 4;
        } else if (!strncmp(begin, "_SL(", 4) || !strncmp(begin, "_SF(", 4)) {
            fill = begin[2] == 'F' ? END : 0;
            length = (int)strtol(begin + 4, &end, 0);
            if (length && *end == ',' && (end = strchr(end, '"')) != NULL) {
                next = end + 1;
            }
        }
        if (next) {
            fwrite(line, 1, begin - line, out);
            line = convert(out, length, fill, next);
        } else {
            fwrite(line, 1, begin + 2 - line, out);
            line = begin + 2;
        }
    }
    fputs(line, out);
}

static int escape_cp932(void) {
    int ch;

    while ((ch = getchar()) != EOF) {
        putchar(ch);
        if ((ch >= 0x81 && ch <= 0x9F) || (ch >= 0xE0 && ch <= 0xFC)) {
            ch = getchar();
            if (ch == EOF) {
                break;
            }
            putchar(ch);
            if (ch == '\\') {
                putchar(ch);
            }
        }
    }
    return 0;
}

int main(int argc, char* argv[]) {
    static char line[LINE_MAX_BYTES];

    if (argc == 2 && !strcmp(argv[1], "--cp932")) {
        return escape_cp932();
    }
    if (argc != 2 || (strcmp(argv[1], "PREVIEWS") && strcmp(argv[1], "SAMPLER"))) {
        fprintf(stderr, "usage: str PREVIEWS|SAMPLER|--cp932 < in > out\n");
        return 1;
    }
    if (!strcmp(argv[1], "SAMPLER")) {
        font = sampler;
    }
    while (fgets(line, sizeof(line), stdin)) {
        rewrite_line(stdout, line);
    }
    return 0;
}
