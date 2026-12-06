#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>

#include "application.h"
#include "felt.h"
#include "window.h"

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
struct _WinTCSolitaireWindowClass
{
    GtkApplicationWindowClass __parent__;
};

struct _WinTCSolitaireWindow
{
    GtkApplicationWindow __parent__;

    // UI
    //
    GtkWidget* felt;
};

//
// GTK TYPE DEFINITION & CTORS
//
G_DEFINE_TYPE(
    WinTCSolitaireWindow,
    wintc_solitaire_window,
    GTK_TYPE_APPLICATION_WINDOW
)

static void wintc_solitaire_window_class_init(
    WINTC_UNUSED(WinTCSolitaireWindowClass* klass)
) {}

static void wintc_solitaire_window_init(
    WinTCSolitaireWindow* self
)
{
    self->felt = wintc_solitaire_felt_new();

    gtk_window_set_default_size(
        GTK_WINDOW(self),
        320,
        200
    );

    gtk_container_add(
        GTK_CONTAINER(self),
        self->felt
    );
}

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_solitaire_window_new(
    WinTCSolitaireApplication* app
)
{
    return GTK_WIDGET(
        g_object_new(
            WINTC_TYPE_SOLITAIRE_WINDOW,
            "application", GTK_APPLICATION(app),
            "title",       "Solitaire",
            NULL
        )
    );
}
