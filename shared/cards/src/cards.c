#include <cairo.h>
#include <gdk/gdk.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <wintc/comgtk.h>

#include "../public/cards.h"

#define N_CARDS WINTC_CARD_DECK_SPACE + 1

//
// STATIC DATA
//
static GdkPixbuf* S_PIXBUFS[N_CARDS] = { 0 };

//
// PUBLIC FUNCTIONS
//
void wintc_cards_draw(
    cairo_t* cr,
    gint     card,
    gint     x,
    gint     y
)
{
    GdkPixbuf* pixbuf = wintc_cards_get_pixbuf(card);

    if (!pixbuf)
    {
        return;
    }

    cairo_save(cr);

    gdk_cairo_set_source_pixbuf(
        cr,
        pixbuf,
        (gdouble) x,
        (gdouble) y
    );
    cairo_paint(cr);

    cairo_restore(cr);
}

GdkPixbuf* wintc_cards_get_pixbuf(
    gint card
)
{
    const gchar* card_id = NULL;
    GError*      error = NULL;

    if (card >= N_CARDS)
    {
        card = WINTC_CARD_DECK_X;
    }

    if (S_PIXBUFS[card])
    {
        return S_PIXBUFS[card];
    }

    if (card < 52)
    {
        gchar s_face_res[] = "xx";

        gint suit = card / 13;
        gint face = card % 13;

        switch (suit)
        {
            case WINTC_CARD_SUIT_CLUBS:    s_face_res[0] = 'c'; break;
            case WINTC_CARD_SUIT_DIAMONDS: s_face_res[0] = 'd'; break;
            case WINTC_CARD_SUIT_HEARTS:   s_face_res[0] = 'h'; break;
            case WINTC_CARD_SUIT_SPADES:   s_face_res[0] = 's'; break;
        }

        switch (face)
        {
            case 0:  s_face_res[1] = 'a'; break;
            case 9:  s_face_res[1] = 't'; break;
            case 10: s_face_res[1] = 'j'; break;
            case 11: s_face_res[1] = 'q'; break;
            case 12: s_face_res[1] = 'k'; break;

            default: s_face_res[1] = '0' + face + 1; break;
        }

        card_id = s_face_res;
    }
    else
    {
        static const gchar* s_deck_res[] = {
            "xo",
            "xx",
            "empty",
            "bkazul",
            "bkbliss",
            "bkcars",
            "bkcrys",
            "bkdesert",
            "bkfish",
            "bkfrog",
            "bklino",
            "bkmoon",
            "bkpixels",
            "bkpower",
            "bkspace"
        };

        card_id = s_deck_res[card - 52];
    }

    // Grab the resource
    //
    gchar* res_path =
        g_strdup_printf(
            "/uk/oddmatics/wintc/cards/%s.png",
            card_id
        );

    S_PIXBUFS[card] =
        gdk_pixbuf_new_from_resource(res_path, &error);

    if (!S_PIXBUFS[card])
    {
        wintc_log_error_and_clear(&error);
    }

    g_free(res_path);

    return S_PIXBUFS[card];
}
