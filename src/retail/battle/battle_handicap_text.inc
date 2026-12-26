// The words of the handicap reels of the Battle Square
#if defined(RETAIL_PAL_DE)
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
#elif defined(RETAIL_PAL_FR)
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
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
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
#elif defined(RETAIL_USA) || defined(RETAIL_PAL)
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
#endif
