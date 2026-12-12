#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/cards.h>
#include <wintc/comgtk.h>

#include "felt.h"
#include "game.h"

#define K_COLS  7
#define K_MIN_W 585

//
// PRIVATE ENUMS
//
enum
{
    PROP_NULL,
    PROP_GAME,
    N_PROPERTIES
};

//
// FORWARD DECLARATIONS
//
static void wintc_solitaire_felt_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
);

static gboolean wintc_solitaire_felt_draw(
    GtkWidget* widget,
    cairo_t*   cr
);

//
// STATIC DATA
//
static gint S_CARD_W = 0;
static gint S_CARD_H = 0;

static GParamSpec* wintc_solitaire_felt_properties[N_PROPERTIES] = { 0 };

//
// GTK OOP CLASS/INSTANCE DEFINITIONS
//
struct _WinTCSolitaireFeltClass
{
    GtkDrawingAreaClass __parent__;
};

struct _WinTCSolitaireFelt
{
    GtkDrawingArea __parent__;

    // State
    //
    WinTCSolitaireGame* game;
};

//
// GTK TYPE DEFINITION & CTORS
//
G_DEFINE_TYPE(
    WinTCSolitaireFelt,
    wintc_solitaire_felt,
    GTK_TYPE_DRAWING_AREA
)

static void wintc_solitaire_felt_class_init(
    WinTCSolitaireFeltClass* klass
)
{
    GObjectClass*   object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);

    object_class->set_property = wintc_solitaire_felt_set_property;

    widget_class->draw = wintc_solitaire_felt_draw;

    wintc_solitaire_felt_properties[PROP_GAME] =
        g_param_spec_pointer(
            "game",
            "Game",
            "The active solitaire game.",
            G_PARAM_WRITABLE | G_PARAM_CONSTRUCT | G_PARAM_EXPLICIT_NOTIFY
        );

    g_object_class_install_properties(
        object_class,
        N_PROPERTIES,
        wintc_solitaire_felt_properties
    );

    // Init card size
    //
    GdkPixbuf* card = wintc_cards_get_pixbuf(WINTC_CARD_DECK_EMPTY);

    S_CARD_W = gdk_pixbuf_get_width(card);
    S_CARD_H = gdk_pixbuf_get_height(card);
}

static void wintc_solitaire_felt_init(
    WINTC_UNUSED(WinTCSolitaireFelt* self)
) {}

//
// CLASS VIRTUAL METHODS
//
static void wintc_solitaire_felt_set_property(
    GObject*      object,
    guint         prop_id,
    const GValue* value,
    GParamSpec*   pspec
)
{
    WinTCSolitaireFelt* felt = WINTC_SOLITAIRE_FELT(object);

    switch (prop_id)
    {
        case PROP_GAME:
            wintc_solitaire_felt_set_game(felt, g_value_get_pointer(value));
            break;

        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static gboolean wintc_solitaire_felt_draw(
    GtkWidget* widget,
    cairo_t*   cr
)
{
    WinTCSolitaireFelt* felt = WINTC_SOLITAIRE_FELT(widget);

    gint my_w = MAX(gtk_widget_get_allocated_width(widget), K_MIN_W);

    cairo_set_source_rgb(cr, 0.0f, 0.5f, 0.0f);
    cairo_paint(cr);

    if (!(felt->game))
    {
        return FALSE;
    }

    // Work out col spacing
    //
    gint card_total_w = S_CARD_W * K_COLS;
    gint remaining    = my_w - card_total_w;
    gint gap          = remaining / (K_COLS + 1); // Gaps are n+1

    // Draw foundations
    //
    for (gint i = 0; i < 4; i++)
    {
        gint top = felt->game->foundations[i];

        if (!top)
        {
            top = WINTC_CARD_DECK_EMPTY;
        }

        wintc_cards_draw(
            cr,
            top,
            my_w - ((gap + S_CARD_W) * (4 - i)),
            10
        );
    }

    return FALSE;
}

//
// PUBLIC FUNCTIONS
//
GtkWidget* wintc_solitaire_felt_new(void)
{
    return GTK_WIDGET(
        g_object_new(
            WINTC_TYPE_SOLITAIRE_FELT,
            NULL
        )
    );
}

void wintc_solitaire_felt_set_game(
    WinTCSolitaireFelt* felt,
    WinTCSolitaireGame* game
)
{
    felt->game = game;

    g_object_notify_by_pspec(
        G_OBJECT(felt),
        wintc_solitaire_felt_properties[PROP_GAME]
    );

    gtk_widget_queue_draw(GTK_WIDGET(felt));
}
