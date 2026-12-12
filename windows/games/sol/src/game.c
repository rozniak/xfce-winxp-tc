#include <glib.h>
#include <gtk/gtk.h>
#include <wintc/comgtk.h>

#include "game.h"

#define N_SHUFFLES 250

//
// FORWARD DECLARATIONS
//
static gint wintc_solitaire_game_draw_tableau(
    WinTCSolitaireGame* game
);

//
// PUBLIC CONSTANTS
//
WinTCSolitaireGameConfig S_DEFAULT_GAME = {
    .draw_three = TRUE,
    .timed      = TRUE,
    .scoring    = WINTC_SOL_SCORING_STANDARD,
    .cumulative = FALSE,

    .outline_drag = FALSE,
    .status       = TRUE
};

//
// PUBLIC FUNCTIONS
//
void wintc_solitaire_game_deal(
    WinTCSolitaireGame* game
)
{
    // Set up the deck
    //
    gint deck[DECK_SIZE] = { 0 };

    for (gint i = 0; i < DECK_SIZE; i++)
    {
        deck[i] = i;
    }

    for (gint i = 0; i < N_SHUFFLES; i++)
    {
        gint idx_a = 0;
        gint idx_b = 0;

        while (idx_a == idx_b)
        {
            idx_a = g_random_int_range(0, DECK_SIZE);
            idx_b = g_random_int_range(0, DECK_SIZE);
        }

        gint tmp = deck[idx_a];

        deck[idx_a] = deck[idx_b];
        deck[idx_b] = tmp;
    }

    // Deal!
    //
    memset(&(game->foundations), 0, sizeof(gint) * 4);

    memcpy(game->tableau_pool, deck, sizeof(gint) * TABLEAU_SIZE);
    memcpy(game->stock, &deck[TABLEAU_SIZE], sizeof(gint) * STOCK_SIZE);

    for (gint i = 0; i < N_PILES - 1; i++)
    {
        game->tableau_n_unturned[i] = i + 1;
    }

    for (gint i = 0; i < N_PILES; i++)
    {
        game->tableau_piles[i][0] = wintc_solitaire_game_draw_tableau(game);
    }
}

//
// PRIVATE FUNCTIONS
//
static gint wintc_solitaire_game_draw_tableau(
    WinTCSolitaireGame* game
)
{
    gint card = 0;
    gint i;

    for (i = 0; i < TABLEAU_SIZE; i++)
    {
        gint next = game->tableau_pool[i];

        if (!next)
        {
            break;
        }

        card = next;
    }

    game->tableau_pool[i] = 0;

    return card;
}
