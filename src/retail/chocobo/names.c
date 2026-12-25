#include "chocobo_retail.h"

// The prizes in the order of enum ChocoboPrizeId: JP space-padded to 9 letters in a 16-byte stride,
// FR/DE/ES space-padded to CHOCOBO_PRIZE_STRIDE - 1 plus terminator, EN 0xFF-padded to CHOCOBO_PRIZE_STRIDE.
#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
u8 g_ChocoboPrizeNames[NUM_CHOCOBO_PRIZES][CHOCOBO_PRIZE_STRIDE] = {
    _S("エルメスのくつ　　"),
    _S("カウンター　　　　"),
    _S("まほうカウンター　"),
    _S("高級腕時計　　　　"),
    _S("タマのすず　　　　"),
    _S("てきよけ　　　　　"),
    _S("ふいうち　　　　　"),
    _S("チョコボの腕輪　　"),
    _S("エーテル　　　　　"),
    _S("エリクサー　　　　"),
    _S("英雄の薬　　　　　"),
    _S("電撃鳥の角　　　　"),
    _S("火龍の牙　　　　　"),
    _S("南極の風　　　　　"),
    _S("雷迅　　　　　　　"),
    _S("火とん　　　　　　"),
    _S("冷気の結晶　　　　"),
    _S("ラストエリクサー　"),
    _S("エーテルターボ　　"),
    _S("ポーション　　　　"),
    _S("フェニックスの尾　"),
    _S("興奮剤　　　　　　"),
    _S("鎮静剤　　　　　　"),
    _S("ハイポーション　　"),
};

#elif defined(RETAIL_PAL_FR)
u8 g_ChocoboPrizeNames[NUM_CHOCOBO_PRIZES][CHOCOBO_PRIZE_STRIDE] = {
    _S("Baskets          "),
    _S("Contre-attaque   "),
    _S("Opposition Magie "),
    _S("Montre précieuse "),
    _S("Clochette de chat"),
    _S("Repousse-ennemi  "),
    _S("Attaque Furtive  "),
    _S("Chocobracelet    "),
    _S("Ether            "),
    _S("Elixir           "),
    _S("Boisson de héros "),
    _S("Plume d'éclair   "),
    _S("Dent de feu      "),
    _S("Vent antarctique "),
    _S("Eclair furtif    "),
    _S("Voile de feu     "),
    _S("Cristal de glace "),
    _S("Mégalixir        "),
    _S("Ether turbo      "),
    _S("Potion           "),
    _S("Queue de Phénix  "),
    _S("Hyper            "),
    _S("Calmant          "),
    _S("Super potion     "),
};

#elif defined(RETAIL_PAL_DE)
u8 g_ChocoboPrizeNames[NUM_CHOCOBO_PRIZES][CHOCOBO_PRIZE_STRIDE] = {
    _S("Sprintschuhe    "),
    _S("Gegenangriff    "),
    _S("Zauberangriff   "),
    _S("Wertvolle Uhr   "),
    _S("Katzenglocke    "),
    _S("Feind weg       "),
    _S("Schleichangriff "),
    _S("Choco-Armband   "),
    _S("Äther           "),
    _S("Elixier         "),
    _S("Heldentrank     "),
    _S("Blitzstrahlrauch"),
    _S("Feuerzahn       "),
    _S("Antarkt. Wind   "),
    _S("Schnellblitz    "),
    _S("Feuerschleier   "),
    _S("Eiskristall     "),
    _S("Megalixier      "),
    _S("Turbo-Äther     "),
    _S("Trank           "),
    _S("Phönix-Feder    "),
    _S("Hyper           "),
    _S("Beruhigungsm.   "),
    _S("Hi-Trank        "),
};

#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
u8 g_ChocoboPrizeNames[NUM_CHOCOBO_PRIZES][CHOCOBO_PRIZE_STRIDE] = {
    _S("Zapatillas      "),
    _S("Contraataque    "),
    _S("Oposición mágica"),
    _S("Reloj precioso  "),
    _S("Cascabel        "),
    _S("Enemigo alejado "),
    _S("Ataque furtivo  "),
    _S("Choco-aro       "),
    _S("Éter            "),
    _S("Elixir          "),
    _S("Bebida héroe    "),
    _S("Pluma rayo      "),
    _S("Colmillo fuego  "),
    _S("Viento antártico"),
    _S("Rayo rápido     "),
    _S("Velo fuego      "),
    _S("Cristal hielo   "),
    _S("Megaelixir      "),
    _S("Éter turbo      "),
    _S("Poción          "),
    _S("Plumaje Fénix   "),
    _S("Hiper           "),
    _S("Tranquilizante  "),
    _S("Poción S        "),
};

#else
u8 g_ChocoboPrizeNames[NUM_CHOCOBO_PRIZES][CHOCOBO_PRIZE_STRIDE] = {
    _SF(16, "Sprint Shoes"),
    _SF(16, "Counter"),
    _SF(16, "Magic Counter"),
    _SF(16, "Precious Watch"),
    _SF(16, "Cat's Bell"),
    _SF(16, "Enemy Away"),
    _SF(16, "Sneak Attack"),
    _SF(16, "Chocobracelet"),
    _SF(16, "Ether"),
    _SF(16, "Elixir"),
    _SF(16, "Hero Drink"),
    _SF(16, "Bolt Plume"),
    _SF(16, "Fire Fang"),
    _SF(16, "Antarctic Wind"),
    _SF(16, "Swift Bolt"),
    _SF(16, "Fire Veil"),
    _SF(16, "Ice Crystal"),
    _SF(16, "Megalixir"),
    _SF(16, "Turbo Ether"),
    _SF(16, "Potion"),
    _SF(16, "Phoenix Down"),
    _SF(16, "Hyper"),
    _SF(16, "Tranquilizer"),
    _SF(16, "Hi-Potion"),
};

#endif

// One structure for the names and the table: the table follows the French names, the only ones that do not fill whole
// words, without a gap. A variable of its own would start at a word boundary.
//
// The Japanese names are three groups of eleven, cut after three, two and four kana. A racer gets the start of one name
// and the end of another one of the same group, with the first effect of the one and the second effect of the other.
// The other releases show only the first CHOCOBO_NAME_LEN letters of a name, for example "DOMINI" for "DOMINIQUE".
ChocoboRacerData g_ChocoboRacerData = {
    {
#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
        {{0x64, 0x4E, 0x7A, 0x31, 0x9C, 0x2D}, {NAME_EFFECT_CLEVER, NAME_EFFECT_NONE}}, // テクノポップ
        {{0x7C, 0x6C, 0x80, 0x2D, 0x88, 0x98}, {NAME_EFFECT_NONE, NAME_EFFECT_NONE}}, // マイムプリン
        {{0x31, 0x9C, 0x2D, 0x1A, 0x9C, 0x66}, {NAME_EFFECT_NONE, NAME_EFFECT_WILD}}, // ポップゼット
        {{0x1E, 0xD0, 0x4E, 0x88, 0x98, 0x0E}, {NAME_EFFECT_STAMINA, NAME_EFFECT_NONE}}, // ダークリング
        {{0x72, 0x6C, 0x58, 0x4C, 0x98, 0x0E}, {NAME_EFFECT_STEADY, NAME_EFFECT_WORST_LINE}}, // ナイスキング
        {{0x1E, 0x98, 0x4E, 0x1E, 0x98, 0x58}, {NAME_EFFECT_UNUSED, NAME_EFFECT_EARLY_SPURT}}, // ダンクダンス
        {{0x24, 0x02, 0x8A, 0x7C, 0x74, 0x6A}, {NAME_EFFECT_WILD, NAME_EFFECT_WORST_LINE}}, // デビルマニア
        {{0x7C, 0x1E, 0x80, 0x58, 0x5E, 0xD0}, {NAME_EFFECT_STAMINA, NAME_EFFECT_NONE}}, // マダムスター
        {{0x62, 0x6C, 0x98, 0x86, 0x6C, 0x66}, {NAME_EFFECT_STAMINA, NAME_EFFECT_NONE}}, // ツインライト
        {{0x7A, 0xD0, 0x58, 0x5C, 0x68, 0x8A}, {NAME_EFFECT_NONE, NAME_EFFECT_STAMINA}}, // ノースソウル
        {{0x54, 0x68, 0x58, 0x10, 0xD0, 0x16}, {NAME_EFFECT_NONE, NAME_EFFECT_NONE}}, // サウスゲージ
        {{0x14, 0x3F, 0x64, 0x6C, 0x70, 0xD0}, {NAME_EFFECT_NONE, NAME_EFFECT_NO_SPURT}}, // ザ　テイオー
        {{0x1E, 0x6C, 0x1E, 0x6C, 0x70, 0xD0}, {NAME_EFFECT_NONE, NAME_EFFECT_STEADY}}, // ダイダイオー
        {{0x54, 0x98, 0x04, 0x88, 0x9C, 0x16}, {NAME_EFFECT_NONE, NAME_EFFECT_NONE}}, // サンブリッジ
        {{0x40, 0x6C, 0x8C, 0x56, 0x2D, 0x8E}, {NAME_EFFECT_NONE, NAME_EFFECT_EARLY_SPURT}}, // ハイレシプロ
        {{0x7E, 0x26, 0x64, 0x4E, 0x74, 0x4A}, {NAME_EFFECT_NONE, NAME_EFFECT_CLEVER}}, // ミドテクニカ
        {{0x82, 0x0A, 0x12, 0xD0, 0x12, 0xD0}, {NAME_EFFECT_FAST_START, NAME_EFFECT_EARLY_SPURT}}, // メガゴーゴー
        {{0x0C, 0x0A, 0x1E, 0x98, 0x54, 0xD0}, {NAME_EFFECT_FAST_START, NAME_EFFECT_UNUSED}}, // ギガダンサー
        {{0x64, 0x86, 0x6E, 0x9C, 0x4E, 0x58}, {NAME_EFFECT_WATER, NAME_EFFECT_NONE}}, // テラエックス
        {{0x7E, 0x58, 0x82, 0x84, 0x88, 0xD0}, {NAME_EFFECT_NONE, NAME_EFFECT_LATE_SPURT}}, // ミスメモリー
        {{0x7E, 0x74, 0x8A, 0x98, 0x8A, 0x98}, {NAME_EFFECT_TIRED, NAME_EFFECT_WORST_LINE}}, // ミニルンルン
        {{0x04, 0x6C, 0x5E, 0x6C, 0x5E, 0x98}, {NAME_EFFECT_WILD, NAME_EFFECT_STAMINA}}, // ブイタイタン
        {{0x58, 0xD0, 0x29, 0xD0, 0x86, 0x98}, {NAME_EFFECT_FAST_START, NAME_EFFECT_EARLY_SPURT}}, // スーパーラン
        {{0x68, 0x8A, 0x66, 0x86, 0x84, 0x58}, {NAME_EFFECT_ROUGH, NAME_EFFECT_NONE}}, // ウルトラモス
        {{0x40, 0x6C, 0x29, 0xD0, 0x40, 0x98}, {NAME_EFFECT_FAST_START, NAME_EFFECT_NONE}}, // ハイパーハン
        {{0x6C, 0xD0, 0x16, 0xD0, 0x82, 0x0E}, {NAME_EFFECT_NONE, NAME_EFFECT_NONE}}, // イージーメグ
        {{0x84, 0xD0, 0x5E, 0xD0, 0x66, 0x98}, {NAME_EFFECT_EARLY_SPURT, NAME_EFFECT_NONE}}, // モータートン
        {{0x7C, 0x9C, 0x4E, 0x58, 0x7A, 0x98}, {NAME_EFFECT_STAMINA, NAME_EFFECT_NONE}}, // マックスノン
        {{0x26, 0x86, 0x12, 0x98, 0x24, 0x58}, {NAME_EFFECT_WATER, NAME_EFFECT_WILD}}, // ドラゴンデス
        {{0x7E, 0x58, 0x5E, 0xD0, 0x12, 0xD0}, {NAME_EFFECT_NONE, NAME_EFFECT_NONE}}, // ミスターゴー
        {{0x6A, 0x98, 0x4E, 0x8A, 0x8E, 0x98}, {NAME_EFFECT_NO_SPURT, NAME_EFFECT_FAST_START}}, // アンクルロン
        {{0x0E, 0x8C, 0xD0, 0x66, 0x96, 0x98}, {NAME_EFFECT_STAMINA, NAME_EFFECT_NONE}}, // グレートワン
        {{0x7C, 0x58, 0x5E, 0xD0, 0x56, 0x98}, {NAME_EFFECT_CLEVER, NAME_EFFECT_NONE}}, // マスターシン
#elif defined(RETAIL_PAL_FR)
        _S("SAM      "),
        _S("BLUES    "),
        _S("TOM      "),
        _S("JEAN     "),
        _S("GÉRARD   "),
        _S("MICHEL   "),
        _S("SANDRA   "),
        _S("JULIE    "),
        _S("ROBERT   "),
        _S("EDWARD   "),
        _S("JACQUES  "),
        _S("ANDRÉ    "),
        _S("FLORE    "),
        _S("PHILIPPE "),
        _S("DOMINIQUE"),
        _S("JONATHAN "),
        _S("MARGOT   "),
        _S("LAURE    "),
        _S("MATTHIAS "),
        _S("JUNIOR   "),
        _S("DAMIEN   "),
        _S("CARL     "),
        _S("SARAH    "),
        _S("MARIE    "),
        _S("FLORENCE "),
        _S("LÉA      "),
        _S("BONAPARTE"),
        _S("PAUL     "),
        _S("PAULINE  "),
        _S("SOPHIE   "),
        _S("AIMÉE    "),
        _S("ANNE     "),
        _S("KEVIN    "),
        _S("BARBARA  "),
        _S("MIMI     "),
        _S("BOB      "),
        _S("GEORGES  "),
        _S("CLAIRE   "),
        _S("FRANÇOIS "),
        // The racers draw from 40 names, so the start of the table behind them can become a name.
#elif defined(RETAIL_PAL_DE)
        _S("KAI    "),
        _S("HELENE "),
        _S("UWE    "),
        _S("TOM    "),
        _S("RALF   "),
        _S("PETER  "),
        _S("MIKE   "),
        _S("SANDY  "),
        _S("JULIA  "),
        _S("MONI   "),
        _S("GERHARD"),
        _S("EDDI   "),
        _S("JAN    "),
        _S("RICHARD"),
        _S("DANIEL "),
        _S("RUTH   "),
        _S("FRANK  "),
        _S("PATRICK"),
        _S("BERND  "),
        _S("HANS   "),
        _S("JENNY  "),
        _S("ROBIN  "),
        _S("MARIO  "),
        _S("KARL   "),
        _S("SARAH  "),
        _S("MARIE  "),
        _S("SAMMY  "),
        _S("PIA    "),
        _S("DAVID  "),
        _S("PAULA  "),
        _S("PAUL   "),
        _S("PETER  "),
        _S("CHRIS  "),
        _S("TONI   "),
        _S("ANDY   "),
        _S("ANNA   "),
        _S("TIM    "),
        _S("ROBERT "),
        _S("GEORG  "),
        _S("ULLI   "),
        _S("ROSA   "),
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
        // \xCA is the letter I with an acute accent, which the font table of tools/str.c does not have.
        _S("SAM    "),
        _S("ELENA  "),
        _S("BRUNO  "),
        _S("TIMOTEO"),
        _S("JUAN   "),
        _S("GUSTAVO"),
        _S("MATEO  "),
        _S("NOELIA "),
        _S("JULIA  "),
        _S("JAVIER "),
        _S("GRACIA "),
        _S("EDUARDO"),
        _S("JAIME  "),
        _S("ALBERTO"),
        _S("DANTE  "),
        _S("ROSA   "),
        _S("SUSANA "),
        _S("ANTONIO"),
        _S("CÉSAR  "),
        _S("CARLOS "),
        _S("OSCAR  "),
        _S("ROBIN  "),
        _S("DAR\xCAO  "),
        _S("ISABEL "),
        _S("JUANAM "),
        _S("ARIANA "),
        _S("SONIA  "),
        _S("L\xCAA    "),
        _S("ANA    "),
        _S("PAULA  "),
        _S("PABLO  "),
        _S("ROBERTO"),
        _S("LUISA  "),
        _S("LORENZO"),
        _S("ANDY   "),
        _S("NANCY  "),
        _S("PERCY  "),
        _S("JORGE  "),
        _S("LUIS   "),
        _S("JENNY  "),
        _S("RICA   "),
#else
        _SF(8, "SAM"),
        _SF(8, "ELEN"),
        _SF(8, "BLUES"),
        _SF(8, "TOM"),
        _SF(8, "JOHN"),
        _SF(8, "GARY"),
        _SF(8, "MIKE"),
        _SF(8, "SANDY"),
        _SF(8, "JU"),
        _SF(8, "LY"),
        _SF(8, "JOEL"),
        _SF(8, "GREY"),
        _SF(8, "EDWARD"),
        _SF(8, "JAMES"),
        _SF(8, "HARVEY"),
        _SF(8, "DAN"),
        _SF(8, "RUDY"),
        _SF(8, "GRAHAM"),
        _SF(8, "FOX"),
        _SF(8, "CLIVE"),
        _SF(8, "SEAN"),
        _SF(8, "YOUNG"),
        _SF(8, "ROBIN"),
        _SF(8, "DARIO"),
        _SF(8, "ARL"),
        _SF(8, "SARA"),
        _SF(8, "MARIE"),
        _SF(8, "SAMMY"),
        _SF(8, "LIA"),
        _SF(8, "KNIGHT"),
        _SF(8, "PAULA"),
        _SF(8, "PAU"),
        _SF(8, "LE"),
        _SF(8, "PETER"),
        _SF(8, "AIMEE"),
        _SF(8, "TERRY"),
        _SF(8, "ANDY"),
        _SF(8, "NANCY"),
        _SF(8, "TIM"),
        _SF(8, "ROBER"),
        _SF(8, "GEORGE"),
        _SF(8, "JENNY"),
        _SF(8, "RICA"),
        _SF(8, "JULIA"), // never drawn: the racers draw from the first 43
#endif
    },
    // Entry i = floor(acos((i - 4096) / 4096) * 2048 / pi), in PSX rotation units.
    {
#include "acos.inc"
    },
};
