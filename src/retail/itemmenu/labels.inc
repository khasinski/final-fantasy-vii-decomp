#if defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_ItemMenuTabLabels[3][ITEM_LABEL_SIZE] = {
    _S("Use"),
    _S("Arrange"),
    _S("Key Items"),
};
u8 g_ItemMenuArrangeLabels[8][ITEM_LABEL_SIZE] = {
    _S("Customize"),
    _S("Field"),
    _S("Battle"),
    _S("Throw"),
    _S("Type"),
    _S("Name"),
    _S("Most"),
    _S("Least"),
};
#elif defined(RETAIL_PAL_FR)
u8 g_ItemMenuTabLabels[3][ITEM_LABEL_SIZE] = {
    _S("Utiliser"),
    _S("Arranger"),
    _S("Eléments-clé"),
};
u8 g_ItemMenuArrangeLabels[10][ITEM_LABEL_SIZE] = {
    _S("Toi-même"),
    _S("Terrain"),
    _S("Combat"),
    _S("Lancer"),
    _S("Type"),
    _S("Nom"),
    _S("Plus"),
    _S("Moins"),
    _S(""),
    _S(""),
};
#elif defined(RETAIL_PAL_DE)
u8 g_ItemMenuTabLabels[3][ITEM_LABEL_SIZE] = {
    _S("Verwenden"),
    _S("Ordnen"),
    _S("Schlüsselobjekte"),
};
u8 g_ItemMenuArrangeLabels[8][ITEM_LABEL_SIZE] = {
    _S("Allein"),
    _S("Feld"),
    _S("Schlacht"),
    _S("Werfen"),
    _S("Typ"),
    _S("Name"),
    _S("Max."),
    _S("Min."),
};
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
u8 g_ItemMenuTabLabels[3][ITEM_LABEL_SIZE] = {
    _S("Usar"),
    _S("Organizar"),
    _S("Elementos clave"),
};
u8 g_ItemMenuArrangeLabels[10][ITEM_LABEL_SIZE] = {
    _S("Tú mismo"),
    _S("Campo"),
    _S("Batalla"),
    _S("Lanzar"),
    _S("Tipo"),
    _S("Nombre"),
    _S("Más"),
    _S("Menos"),
    _S(""),
    _S(""),
};
#endif
