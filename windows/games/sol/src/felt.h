#ifndef __FELT_H__
#define __FELT_H__

#include <glib.h>
#include <gtk/gtk.h>

#include "game.h"

//
// GTK OOP BOILERPLATE
//
#define WINTC_TYPE_SOLITAIRE_FELT (wintc_solitaire_felt_get_type())

G_DECLARE_FINAL_TYPE(
    WinTCSolitaireFelt,
    wintc_solitaire_felt,
    WINTC,
    SOLITAIRE_FELT,
    GtkDrawingArea
)

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_solitaire_felt_new(void);

void wintc_solitaire_felt_set_game(
    WinTCSolitaireFelt* felt,
    WinTCSolitaireGame* game
);

#endif
