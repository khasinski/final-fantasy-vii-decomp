#ifndef RETAIL_MENU_LAYOUT_H
#define RETAIL_MENU_LAYOUT_H

// The localized menus draw into a larger double buffer than the Japanese ones.
#if !defined(RETAIL_JP) && !defined(RETAIL_JP_INT)
#define MENU_LOCALIZED
#define MENU_POLY_BUFFER_SIZE 0x3400
#ifdef RETAIL_PAL_DE
#define ELEMENT_NAME_SIZE 12
#else
#define ELEMENT_NAME_SIZE 10
#endif

#if defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define DISCARD_LABEL_SIZE 40
#elif defined(RETAIL_PAL_FR)
#define DISCARD_LABEL_SIZE 34
#else
#define DISCARD_LABEL_SIZE 36
#endif

#if defined(RETAIL_PAL_FR)
#define MATERIA_LABEL_SIZE 26
#elif defined(RETAIL_PAL_DE)
#define MATERIA_LABEL_SIZE 28
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define MATERIA_LABEL_SIZE 30
#else
#define MATERIA_LABEL_SIZE 20
#endif
#endif

#endif
