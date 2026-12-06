#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/cards.h>
#include <wintc/comgtk.h>

#include "felt.h"

//
// FORWARD DECLARATIONS
//
static gboolean wintc_solitaire_felt_draw(
    GtkWidget* widget,
    cairo_t*   cr
);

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
}

static void wintc_solitaire_felt_init(
    WINTC_UNUSED(WinTCSolitaireFelt* self)
) {}

//
// CLASS VIRTUAL METHODS
//
static gboolean wintc_solitaire_felt_draw(
    WINTC_UNUSED(GtkWidget* widget),
    cairo_t* cr
)
{
    cairo_set_source_rgb(cr, 0.0f, 0.5f, 0.0f);
    cairo_paint(cr);

    // Testing...
    //
    wintc_cards_draw(cr, (WINTC_CARD_SUIT_HEARTS * 13) + 1, 10, 10);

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
