#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/cards.h>
#include <wintc/comgtk.h>

#include "felt.h"

#define K_COLS  7
#define K_MIN_W 585

//
// FORWARD DECLARATIONS
//
static gboolean wintc_solitaire_felt_draw(
    GtkWidget* widget,
    cairo_t*   cr
);

//
// STATIC DATA
//
static gint S_CARD_W = 0;
static gint S_CARD_H = 0;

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
//    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);

    widget_class->draw = wintc_solitaire_felt_draw;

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
static gboolean wintc_solitaire_felt_draw(
    GtkWidget* widget,
    cairo_t*   cr
)
{
    gint my_w = MAX(gtk_widget_get_allocated_width(widget), K_MIN_W);

    cairo_set_source_rgb(cr, 0.0f, 0.5f, 0.0f);
    cairo_paint(cr);

    // Work out col spacing
    //
    gint card_total_w = S_CARD_W * K_COLS;
    gint remaining    = my_w - card_total_w;
    gint gap          = remaining / (K_COLS + 1); // Gaps are n+1

    // Testing...
    //
    for (gint i = 0; i < K_COLS; i++)
    {
        wintc_cards_draw(
            cr,
            WINTC_CARD_DECK_EMPTY,
            gap + ((gap + S_CARD_W) * i),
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
