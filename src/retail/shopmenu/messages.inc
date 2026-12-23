#if defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_ShopTitles[9][SHOP_TITLE_SIZE] = {
    _S("Item Shop"),
    _S("Weapon Shop"),
    _S("Item Shop"),
    _S("Materia Shop"),
    _S("General Store"),
    _S("Vegetable Store"),
    _S("Accessory Shop"),
    _S("Tool Shop"),
    _S("Hotel Shop"),
};
u8 g_ShopMessages[2][SHOP_MESSAGE_COUNT][46] = {
    {
        _S("Welcome!"),
        _S("What would you like to buy?"),
        _S("How many would you like?!"),
        _S("What would you like to sell?!"),
        _S("How many would you like to sell?!"),
        _S("Thank You!"),
        _S("Thank You!"),
        _S("You don't have enough money!"),
        _S(""),
    },
    {
        _S("Howdy!"),
        _S("What ken I do ya fer?"),
        _S("How many of 'em you want?"),
        _S("You got sumthin' ta sell?"),
        _S("How many ya want?"),
        _S("Much Obliged!"),
        _S("Y'all come back now, y'hear?"),
        _S("This some sorta joke? You ain't got enough!"),
        _S(""),
    },
};
#elif defined(RETAIL_PAL_FR)
u8 g_ShopTitles[9][SHOP_TITLE_SIZE] = {
    _S("Magasin d'éléments"),
    _S("Magasin d'armes"),
    _S("Magasin d'éléments"),
    _S("Magasin de Materia"),
    _S("Grand magasin"),
    _S("Magasin de légumes"),
    _S("Mag. d'accessoires"),
    _S("Magasin d'outillage"),
    _S("Magasin hôtelier"),
};
u8 g_ShopMessages[2][SHOP_MESSAGE_COUNT][46] = {
    {
        _S("Bienvenue !"),
        _S("Que veux-tu acheter ?"),
        _S("Combien en veux-tu ?"),
        _S("Que veux-tu vendre ?"),
        _S("Combien veux-tu en vendre ?"),
        _S("Merci !"),
        _S("Merci !"),
        _S("Tu n'as pas assez d'argent !"),
        _S(""),
    },
    {
        _S("Salut !"),
        _S("Qu'est-ce que je peux faire pour toi ?"),
        _S("Combien en veux-tu ?"),
        _S("As-tu quelque chose à vendre ?"),
        _S("Combien en veux-tu ?"),
        _S("Je t'en prie !"),
        _S("T'as intérêt de revenir, d'accord ?"),
        _S("C'est une blague, ou quoi ?"),
        _S(""),
    },
};
#elif defined(RETAIL_PAL_DE)
u8 g_ShopTitles[9][SHOP_TITLE_SIZE] = {
    _S("Objektladen"),
    _S("Waffengeschäft"),
    _S("Objektladen"),
    _S("Substanzladen"),
    _S("Gemischtwaren"),
    _S("Gemüseladen"),
    _S("Zubehörladen"),
    _S("Werkzeugladen"),
    _S("Hotelladen"),
};
u8 g_ShopMessages[2][SHOP_MESSAGE_COUNT][46] = {
    {
        _S("Willkommen!"),
        _S("Was möchtest du kaufen?"),
        _S("Wie viele willst du davon?"),
        _S("Was möchtest du verkaufen?"),
        _S("Wie viele willst du verkaufen?"),
        _S("Danke!"),
        _S("Danke!"),
        _S("Du hast nicht genug Geld!"),
        _S(""),
    },
    {
        _S("Guten Tag!"),
        _S("Wie kann ich behilflich sein?"),
        _S("Wie viele willst du davon?"),
        _S("Hast du was zu verkaufen?"),
        _S("Wie viele willst du?"),
        _S("Vielen Dank!"),
        _S("Ihr werdet doch alle zurückkommen!"),
        _S("Soll das ein Witz sein? Das ist nicht genug!"),
        _S(""),
    },
};
#else
u8 g_ShopTitles[9][SHOP_TITLE_SIZE] = {
    _S("Alm de elem"),
    _S("Alm de armas"),
    _S("Alm de elem"),
    _S("Alm de materia"),
    _S("Almacén general"),
    _S("Alm de verdur"),
    _S("Alm de acces"),
    _S("Alm de herram"),
    _S("Tienda de hotel"),
};
u8 g_ShopMessages[2][SHOP_MESSAGE_COUNT][46] = {
    {
        _S("¡Bienvenido!"),
        _S("¿Qué deseas comprar?"),
        _S("¿Cuántos quiere?s"),
        _S("¿Qué quieres vender?"),
        _S("¿Cuántos quiere vender?"),
        _S("¡Gracias!"),
        _S("¡Gracias!"),
        _S("¡No tiene bastante dinero!"),
        _S(""),
    },
    {
        _S("¡Bienvenido!"),
        _S("¿Qué deseas comprar?"),
        _S("¿Cuántos quiere?s"),
        _S("¿Qué quieres vender?"),
        _S("¿Cuántos quiere vender?"),
        _S("¡Gracias!"),
        _S("¡Gracias!"),
        _S("¡No tiene bastante dinero!"),
        _S(""),
    },
};
#endif
