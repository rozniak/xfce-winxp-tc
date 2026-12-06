#ifndef __CARDS_CARDS_H__
#define __CARDS_CARDS_H__

#include <cairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>

//
// PUBLIC ENUMS
//
enum
{
    WINTC_CARD_SUIT_CLUBS,
    WINTC_CARD_SUIT_DIAMONDS,
    WINTC_CARD_SUIT_HEARTS,
    WINTC_CARD_SUIT_SPADES
};

enum
{
    WINTC_CARD_DECK_O = 52,
    WINTC_CARD_DECK_X,
    WINTC_CARD_DECK_EMPTY,
    WINTC_CARD_DECK_AZUL,
    WINTC_CARD_DECK_BLISS,
    WINTC_CARD_DECK_CARS,
    WINTC_CARD_DECK_CRYSTAL,
    WINTC_CARD_DECK_DESERT,
    WINTC_CARD_DECK_FISH,
    WINTC_CARD_DECK_FROG,
    WINTC_CARD_DECK_LINO,
    WINTC_CARD_DECK_MOON,
    WINTC_CARD_DECK_PIXELS,
    WINTC_CARD_DECK_POWER,
    WINTC_CARD_DECK_SPACE,
};

//
// PUBLIC FUNCTIONS
//
void wintc_cards_draw(
    cairo_t* cr,
    gint     card,
    gint     x,
    gint     y
);
GdkPixbuf* wintc_cards_get_pixbuf(
    gint card
);

#endif
