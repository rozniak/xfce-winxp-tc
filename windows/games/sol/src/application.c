#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>

#include "application.h"
#include "window.h"

#define S_APP_ID "uk.co.oddmatics.wintc.sol"

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
struct _WinTCSolitaireApplicationClass
{
    GtkApplicationClass __parent__;
};

struct _WinTCSolitaireApplication
{
    GtkApplication __parent__;
};

//
// FORWARD DECLARATIONS
//
static void wintc_solitaire_application_activate(
    GApplication* application
);
static void wintc_solitaire_application_startup(
    GApplication* application
);

//
// GTK TYPE DEFINITIONS & CTORS
//
G_DEFINE_TYPE(
    WinTCSolitaireApplication,
    wintc_solitaire_application,
    GTK_TYPE_APPLICATION
)

static void wintc_solitaire_application_class_init(
    WinTCSolitaireApplicationClass* klass
)
{
    GApplicationClass* application_class = G_APPLICATION_CLASS(klass);

    application_class->activate = wintc_solitaire_application_activate;
    application_class->startup  = wintc_solitaire_application_startup;
}

static void wintc_solitaire_application_init(
    WINTC_UNUSED(WinTCSolitaireApplication* self)
) { }

//
// CLASS VIRTUAL METHODS
//
static void wintc_solitaire_application_activate(
    GApplication* application
)
{
    GtkWidget* new_window =
        wintc_solitaire_window_new(WINTC_SOLITAIRE_APPLICATION(application));

    gtk_widget_show_all(new_window);
}

static void wintc_solitaire_application_startup(
    GApplication* application
)
{
    (G_APPLICATION_CLASS(wintc_solitaire_application_parent_class))
        ->startup(application);

    g_set_prgname(S_APP_ID);
}

//
// PUBLIC FUNCTIONS
//
WinTCSolitaireApplication* wintc_solitaire_application_new(void)
{
    return WINTC_SOLITAIRE_APPLICATION(
        g_object_new(
            wintc_solitaire_application_get_type(),
            "application-id", S_APP_ID,
            NULL
        )
    );
}
