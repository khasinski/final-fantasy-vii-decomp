//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The words of the battle windows after the first Japanese release. Statuses that are never shown have
// placeholder names.
#include "battle/battle.h"
#include "battle_text.h"

#if defined(RETAIL_JP_INT)
u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE] = {
    _S("うんこ"),
    _S("うんこ"),
    _S("すいみん"),
    _S("どく"),
    _S("かなしい"),
    _S("いかり"),
    _S("こんらん"),
    _S("ちんもく"),
    _S("ヘイスト"),
    _S("スロウ"),
    _S("ストップ"),
    _S("うんこ"),
    _S("うんこ"),
    _S("うんこ"),
    _S("せきか"),
    _S("リジェネ"),
    _S("うんこ"),
    _S("うんこ"),
    _S("リフレク"),
    _S("リフアブ"),
    _S("シールド"),
    _S("うんこ"),
    _S("うんこ"),
    _S("バーサク"),
    _S("むてき"),
    _S("まひ"),
    _S("くらやみ"),
    _S("うんこ"),
    _S("うんこ"),
    _S("うんこ"),
    _S("うんこ"),
    _S("うんこ"),
};
#elif defined(RETAIL_PAL_DE)
u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE] = {
    _S("Ñ"),
    _S("Ñ"),
    _S("Schlaf"),
    _S("Gift"),
    _S("Traurigkeit"),
    _S("Zorn"),
    _S("Verwirrung"),
    _S("Stummheit"),
    _S("Schnell"),
    _S("Langsam"),
    _S("Stop"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Versteinerung"),
    _S("regen"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Reflektieren"),
    _S("Doppel"),
    _S("Schild"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Toll"),
    _S("Einzigartig"),
    _S("Lähmung"),
    _S("Dunkelheit"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
};
u8 g_BattleCoinTitleText[28] = _S("Wieviel willst du ausgeben?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("Nach");
u8 g_BattleCoinHeldText[20] = _S("Gil auf der Hand");
u8 g_HandicapTitleText[8] = _S("Weiter?");
u8 g_HandicapOptionsText[12] = _S("Ja     Nein");
// the points, the start, the intro and a title that is never shown
u8 g_HandicapTexts[4][HANDICAP_TEXT_SIZE] = {
    _S("Vorhandene Schlachtpunkte"),
    _S("Schlitzstart!"),
    _S("TOLL!!"),
    _S("Gewonnene Schlachtpunkte"),
};
u8 g_HandicapLongNames[25][HANDICAP_NAME_SIZE] = {
    _S("Ok, dann los!"),
    _S("“Zaubersubstanz kaputt.”"),
    _S("“Aufrufsubstanz kaputt.”"),
    _S("“Support-Substanz kaputt.”"),
    _S("“Unabhängige Substanz kaputt.”"),
    _S("“Befehlssubstanz kaputt.”"),
    _S("“Alle Substanz kaputt.”"),
    _S("“Zubehör kaputt.”"),
    _S("“Objektbefehl ist versiegelt.”"),
    _S("“Rüstzeug kaputt.”"),
    _S("“Waffe kaputt.”"),
    _S("“1/2 Geschwindigkeit.”"),
    _S("“1/2 Genauigkeit.”"),
    _S("“Minimum”"),
    _S("“Gift”"),
    _S("“Kröte”"),
    _S("“Zeit x30 Schaden.”"),
    _S("“5 Ebenen zurück.”"),
    _S("“10 Ebenen zurück.”"),
    _S("“1/2 HP.”"),
    _S("“1/2 MP.”"),
    _S("“1/2 HP&MP.”"),
    _S("“Null MP.”"),
    _S("“Jaa! Keine Behinderung!!”"),
    _S("“HP wiederhergestellt.”"),
};
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("Besorgt um die anderen Mitglieder?"),
    _S("Ja, ein bißchen"),
    _S("Eigentlich nicht"),
};
#elif defined(RETAIL_PAL_FR)
u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE] = {
    _S("Ñ"),
    _S("Ñ"),
    _S("Sommeil"),
    _S("Poison"),
    _S("Tristesse"),
    _S("Fureur"),
    _S("Confusion"),
    _S("Silence"),
    _S("Hâte"),
    _S("Ralentir"),
    _S("Arrêter"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Pétrifier"),
    _S("regen"),
    _S("Ñ"),
    _S("Ñ"),
    _S("reflet"),
    _S("Double"),
    _S("Bouclier"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Folie"),
    _S("Sans pareil"),
    _S("Paralyser"),
    _S("Obscurité"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
};
u8 g_BattleCoinTitleText[24] = _S("Combien vas-tu faire ?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("Après");
u8 g_BattleCoinHeldText[16] = _S("Gils en main");
u8 g_HandicapTitleText[12] = _S("Continuer ?");
u8 g_HandicapOptionsText[32] = _S("Bien sûr !    Sûrement pas !");
// the points, the start, the intro and a title that is never shown
u8 g_HandicapTexts[4][HANDICAP_TEXT_SIZE] = {
    _S("Nombre actuel de points de combat"),
    _S("Démarrage de la roulette !"),
    _S("SUPER !!"),
    _S("Gagné : points de combat"),
};
u8 g_HandicapLongNames[25][HANDICAP_NAME_SIZE] = {
    _S("Alors, vas-y !"),
    _S("“Materia magique cassée.”"),
    _S("“Materia d'invocation cassée.”"),
    _S("“Materia de soutien cassée.”"),
    _S("“Materia indépendante cassée.”"),
    _S("“Materia de commande cassée.”"),
    _S("“Toute la materia est cassée.”"),
    _S("“Accessoire cassé.”"),
    _S("“Commande élément scellée.”"),
    _S("“Armure cassée.”"),
    _S("“Arme cassée.”"),
    _S("“1/2 vitesse.”"),
    _S("“1/2 précision.”"),
    _S("“Minimum”"),
    _S("“Poison”"),
    _S("“Crapaud”"),
    _S("“Perte de temps x30.”"),
    _S("“Baisse de 5 niveaux.”"),
    _S("“Baisse de 10 niveaux.”"),
    _S("“1/2 HP.”"),
    _S("“1/2 MP.”"),
    _S("“1/2 HP&MP.”"),
    _S("“Zéro MP.”"),
    _S("“Oui ! Aucune !!”"),
    _S("“HP restaurés.”"),
};
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("Inquiet pour les autres membres ?"),
    _S("Ouais, un peu"),
    _S("Pas vraiment"),
};
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE] = {
    _S("Ñ"),
    _S("Ñ"),
    _S("dormir"),
    _S("veneno"),
    _S("tristeza"),
    _S("furia"),
    _S("confusión"),
    _S("silencio"),
    _S("prisa"),
    _S("despacio"),
    _S("parar"),
    _S("Ñ"),
    _S("Ñ"),
    _S("Ñ"),
    _S("petrificar"),
    _S("regenerar"),
    _S("Ñ"),
    _S("Ñ"),
    _S("reflejar"),
    _S("doble"),
    _S("escudo"),
    _S("Ñ"),
    _S("Ñ"),
    _S("loco"),
    _S("sin igual"),
    _S("paralizar"),
    _S("oscuridad"),
};
u8 g_BattleCoinTitleText[24] = _S("¿Cuánto vas a aumentar?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("Después");
u8 g_BattleCoinHeldText[16] = _S("Gil al contado");
u8 g_HandicapTitleText[8] = _S("¿Sigo?");
u8 g_HandicapOptionsText[32] = _S("¡Por supuesto!  ¡Claro que no!");
// the points, the start, the intro and a title that is never shown
u8 g_HandicapTexts[4][HANDICAP_TEXT_SIZE] = {
    _S("Puntos de batalla actuales"),
    _S("¡Inicio de ranura!"),
    _S("¡¡BIEN!!"),
    _S("Puntos de batalla ganados "),
};
u8 g_HandicapLongNames[25][HANDICAP_NAME_SIZE] = {
    _S("¡Pues ve a por ello!"),
    _S("“Se ha roto la Materia Magia.”"),
    _S("“Se ha roto la Materia Invocada.”"),
    _S("“Se ha roto la Materia Apoyo.”"),
    _S("“Se ha roto la Materia Independiente.”"),
    _S("“Se ha roto la Materia Comando.”"),
    _S("“Se ha roto la Materia Todos.”"),
    _S("“Se ha roto el accesorio.”"),
    _S("“Se ha sellado el comando elemento.”"),
    _S("“Se ha roto la armadura.”"),
    _S("“Se ha roto Arma.”"),
    _S("“1/2 velocidad.”"),
    _S("“1/2 exactitud.”"),
    _S("“Mínimo”"),
    _S("“Veneno”"),
    _S("“Sapo”"),
    _S("“Daño de tiempo x30.”"),
    _S("“5 niveles por debajo.”"),
    _S("“10 niveles por debajo.”"),
    _S("“1/2 PG.”"),
    _S("“1/2 PM.”"),
    _S("“1/2 PG&PM.”"),
    _S("“Cero PM.”"),
    _S("“¡Sííí! ¡No válidos!“!"),
    _S("“PG restaurado.”"),
};
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("¿Preocupado por los demás miembros?"),
    _S("Sí, un poco "),
    _S("Realmente no "),
};
#elif defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE] = {
    _S(""),
    _S(""),
    _S("Sleep"),
    _S("Poison"),
    _S("Sadness"),
    _S("Fury"),
    _S("Confusion"),
    _S("Silence"),
    _S("Haste"),
    _S("Slow"),
    _S("Stop"),
    _S(""),
    _S(""),
    _S(""),
    _S("Petrify"),
    _S("Regen"),
    _S(""),
    _S(""),
    _S("Reflect"),
    _S("Dual"),
    _S("Shield"),
    _S(""),
    _S(""),
    _S("Berserk"),
    _S("Peerless"),
    _S("Paralyze"),
    _S("Darkness"),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
};
u8 g_BattleCoinTitleText[28] = _S("How much will you raise?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("After");
u8 g_BattleCoinHeldText[12] = _S("Gil on hand");
u8 g_HandicapTitleText[12] = _S("Keep goin'?");
u8 g_HandicapOptionsText[24] = _S("Off course!    No, way!");
// the points, the start, the intro and a title that is never shown
u8 g_HandicapTexts[4][HANDICAP_TEXT_SIZE] = {
    _S("Current Battle Points"),
    _S("Slot start!"),
    _S("GREAT!!"),
    _S("Earned Battle Points"),
};
u8 g_HandicapLongNames[25][HANDICAP_NAME_SIZE] = {
    _S("Then, go for it!"),
    _S("Magic Materia is broken."),
    _S("Summon Materia is broken."),
    _S("Support Materia is broken."),
    _S("Independent Materia is broken."),
    _S("Command Materia is broken."),
    _S("All Materia is broken."),
    _S("Accessory is broken."),
    _S("Item command is sealed."),
    _S("Armor is broken."),
    _S("Weapon is broken."),
    _S("1/2 speed."),
    _S("1/2 accuracy."),
    _S("Minimum"),
    _S("Poison"),
    _S("Toad"),
    _S("Time x30 damage."),
    _S("Down 5 levels."),
    _S("Down 10 levels."),
    _S("1/2 HP."),
    _S("1/2 MP."),
    _S("1/2 HP&MP."),
    _S("Zero MP."),
    _S("Yesss! No handicapp!"),
    _S("HP restored."),
};
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("Worried about the other members?"),
    _S("Yeah, a little"),
    _S("Not really"),
};
#endif
