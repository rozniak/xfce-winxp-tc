#ifndef __APPLICATION_H__
#define __APPLICATION_H__

#include <glib.h>
#include <gtk/gtk.h>

//
// GTK OOP BOILERPLATE
//
#define WINTC_TYPE_SOLITAIRE_APPLICATION (wintc_solitaire_application_get_type())

G_DECLARE_FINAL_TYPE(
    WinTCSolitaireApplication,
    wintc_solitaire_application,
    WINTC,
    SOLITAIRE_APPLICATION,
    GtkApplication
)

//
// PUBLIC FUNCTIONS
//
WinTCSolitaireApplication* wintc_solitaire_application_new(void);

#endif
