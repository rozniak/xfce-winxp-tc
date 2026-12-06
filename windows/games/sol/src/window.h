#ifndef __WINDOW_H__
#define __WINDOW_H__

#include <glib.h>
#include <gtk/gtk.h>

#include "application.h"

//
// GTK OOP BOILERPLATE
//
#define WINTC_TYPE_SOLITAIRE_WINDOW (wintc_solitaire_window_get_type())

G_DECLARE_FINAL_TYPE(
    WinTCSolitaireWindow,
    wintc_solitaire_window,
    WINTC,
    SOLITAIRE_WINDOW,
    GtkApplicationWindow
)

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_solitaire_window_new(
    WinTCSolitaireApplication* app
);

#endif
