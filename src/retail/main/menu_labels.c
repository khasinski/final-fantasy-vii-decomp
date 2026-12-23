//! PSYQ=3.3 CC1=2.7.2 COMM=true
// Texts of the main menu in the language of each release. The tables of the demo are in menu.c and materia.c.
#include "../menu_layout.h"

#if defined(RETAIL_PAL_DE)
#define MENU_LABEL_SIZE 18
#elif defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define MENU_LABEL_SIZE 20
#else
#define MENU_LABEL_SIZE 12
#endif
#include <game.h>

u8 g_MateriaDummyText[] = _S("うんこ"); // not used

// by Labels
u8 g_MenuLabels[][MENU_LABEL_SIZE] = {
#if defined(RETAIL_USA) || defined(RETAIL_PAL)
    _S("Item"),
    _S("Magic"),
    _S("Materia"),
    _S("Equip"),
    _S("Status"),
    _S("Order"),
    _S("Limit"),
    _S("Config"),
    _S("PHS"),
    _S("Save"),
    _S("Uso"),
    _S("Beginner"),
    _S("Uso"),
    _S("Uso"),
    _S("Time"),
    _S("Gil"),
    _S("next level"),
    _S("Limit level"),
    _S("Tutorial"),
    _S("Under"),
    _S("LEVEL UP"),
    _S("Fury"),
    _S("Sadness"),
#elif defined(RETAIL_PAL_FR)
    _S("Elément"),
    _S("Magie"),
    _S("Materia"),
    _S("Equiper"),
    _S("Etat"),
    _S("Placer"),
    _S("Limite"),
    _S("Config"),
    _S("PHS"),
    _S("Enregistrer"),
    _S("Uso"),
    _S("Débutant"),
    _S("Uso"),
    _S("Uso"),
    _S("Tps"),
    _S("Gils"),
    _S("NV suiv."),
    _S("Limites"),
    _S("Comment jouer"),
    _S("Sous"),
    _S("NV+1"),
    _S("Fureur"),
    _S("Triste"),
#elif defined(RETAIL_PAL_DE)
    _S("Objekt"),
    _S("Zauber"),
    _S("Substanz"),
    _S("Ausrüsten"),
    _S("Status"),
    _S("Anordnen"),
    _S("Limit"),
    _S("Konfig"),
    _S("PHS"),
    _S("Speichern"),
    _S("Verwendung"),
    _S("Anfänger"),
    _S("Verwendung"),
    _S("Verwendung"),
    _S("Zeit"),
    _S("Gil"),
    _S("Nächst. EB"),
    _S("Limit-Ebene"),
    _S("Anleitung"),
    _S("Unter"),
    _S("EB+1"),
    _S("Zorn"),
    _S("Traurigk."),
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
    _S("Elemento"),
    _S("Magia"),
    _S("Materia"),
    _S("Equipo"),
    _S("Estado"),
    _S("Orden"),
    _S("Límite"),
    _S("Config"),
    _S("PHS"),
    _S("Guardar"),
    _S("Uso"),
    _S("Principiante"),
    _S("Uso"),
    _S("Uso"),
    _S("Tmp"),
    _S("Gil"),
    _S("Sig. NV"),
    _S("NV Límite"),
    _S("Tutorial"),
    _S("Debajo de"),
    _S("NV+1"),
    _S("Furia"),
    _S("Tristeza"),
#else
    _S("アイテム"),
    _S("まほう"),
    _S("マテリア"),
    _S("そうび"),
    _S("ステータス"),
    _S("たいけい"),
    _S("リミット"),
    _S("コンフィグ"),
    _S("ＰＨＳ"),
    _S("セーブ"),
    _S("うそたいけい"),
    _S("ビギナー"),
    _S("うそたいけい"),
    _S("うそたいけい"),
    _S("じかん"),
    _S("ギル"),
    _S("つぎのレベルまであと"),
    _S("リミットレベル"),
    _S("チュートリアル"),
    _S("こうじちゅう"),
    _S("ＬＥＶＥＬ　ＵＰ"),
    _S("いかり"),
    _S("かなしい"),
    // The results screen prints these after the name of a limit break or materia
    _S("をあみだした。"),
    _S("がうまれた。"),
#endif
};

// HP, MP and level. English and Japanese use the table of the demo.
#if defined(RETAIL_PAL_FR)
u8 g_PartyStatLabels[][8] = {_S("ＨＰ"), _S("ＭＰ"), _S("ＮＶ")};
#elif defined(RETAIL_PAL_DE)
u8 g_PartyStatLabels[][8] = {_S("ＨＰ"), _S("ＭＰ"), _S("ＥＢ")};
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
u8 g_PartyStatLabels[][8] = {_S("ＰＧ"), _S("ＰＭ"), _S("ＮＶ")};
#endif
