#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>

#include "application.h"
#include "felt.h"
#include "game.h"
#include "window.h"

//
// FORWARD DECLARATIONS
//
static void wintc_solitaire_window_finalize(
    GObject* object
);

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

    // State
    //
    WinTCSolitaireGame* game;

    // UI
    //
    GtkWidget* felt;
    GtkWidget* menu_main;
    GtkWidget* status_main;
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
    WinTCSolitaireWindowClass* klass
)
{
    GObjectClass*   object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);

    object_class->finalize = wintc_solitaire_window_finalize;

    gtk_widget_class_set_template_from_resource(
        widget_class,
        "/uk/oddmatics/wintc/sol/solwnd.ui"
    );

    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCSolitaireWindow,
        felt
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCSolitaireWindow,
        menu_main
    );
    gtk_widget_class_bind_template_child(
        widget_class,
        WinTCSolitaireWindow,
        status_main
    );
}

static void wintc_solitaire_window_init(
    WinTCSolitaireWindow* self
)
{
    g_type_ensure(WINTC_TYPE_SOLITAIRE_FELT);

    gtk_widget_init_template(GTK_WIDGET(self));

    gtk_window_set_default_size(
        GTK_WINDOW(self),
        585,
        404
    );

    // Attach menu model
    //
    GtkBuilder* builder =
        gtk_builder_new_from_resource("/uk/oddmatics/wintc/sol/menusol.ui");

    gtk_menu_shell_bind_model(
        GTK_MENU_SHELL(self->menu_main),
        G_MENU_MODEL(gtk_builder_get_object(builder, "menu")),
        NULL,
        FALSE
    );

    g_object_unref(builder);

    // Init game
    //
    self->game = g_new0(WinTCSolitaireGame, 1);

    self->game->config = S_DEFAULT_GAME; // FIXME: Load config

    wintc_solitaire_game_deal(self->game);

    wintc_solitaire_felt_set_game(
        WINTC_SOLITAIRE_FELT(self->felt),
        self->game
    );
}

//
// CLASS VIRTUAL METHODS
//
static void wintc_solitaire_window_finalize(
    GObject* object
)
{
    WinTCSolitaireWindow* wnd = WINTC_SOLITAIRE_WINDOW(object);

    g_free(wnd->game);

    (G_OBJECT_CLASS(wintc_solitaire_window_parent_class))
        ->finalize(object);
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
