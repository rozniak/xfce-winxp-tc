#ifndef __GAME_H__
#define __GAME_H__

#include <glib.h>

#define DECK_SIZE       52
#define TABLEAU_SIZE    28 // 1+2+3+4+5+6+7
#define STOCK_SIZE      (DECK_SIZE - TABLEAU_SIZE)
#define N_PILES         7
#define N_CARDS_IN_SUIT 13

//
// PUBLIC ENUMS
//
typedef enum
{
    WINTC_SOL_SCORING_NONE,
    WINTC_SOL_SCORING_STANDARD,
    WINTC_SOL_SCORING_VEGAS
} WinTCSolitaireScoringKind;

//
// PUBLIC STRUCTURES
//
typedef struct _WinTCSolitaireGameConfig
{
    gboolean                  draw_three;
    gboolean                  timed;
    WinTCSolitaireScoringKind scoring; 
    gboolean                  cumulative;

    gboolean outline_drag;
    gboolean status;
} WinTCSolitaireGameConfig;

typedef struct _WinTCSolitaireGame
{
    WinTCSolitaireGameConfig config;

    gint foundations[4];
    gint tableau_n_unturned[6];
    gint tableau_piles[N_PILES][N_CARDS_IN_SUIT];
    gint tableau_pool[TABLEAU_SIZE];
    gint stock[DECK_SIZE - TABLEAU_SIZE];
} WinTCSolitaireGame;

//
// STATIC DATA
//
extern WinTCSolitaireGameConfig S_DEFAULT_GAME;

//
// PUBLIC FUNCTIONS
//
void wintc_solitaire_game_deal(
    WinTCSolitaireGame* game
);

#endif
