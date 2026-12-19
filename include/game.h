#ifndef __GAME_H__
#define __GAME_H__

typedef enum
{
    GAME_ERROR = -1,
    GAME_TITLE,
    GAME_PAUSED,
    GAME_PLAYING,
    GAME_WON,
    GAME_LOST
}GameState;

void game_set_state(GameState state);

GameState game_get_state();

/**
 * @brief pauses the game state
 * @return a paused GameState
 *
 * WARNING: only call after game init
 */
void game_pause();
/**
 * @brief plays the game state
 * @return a paused GameState
 *
 * WARNING: only call after game init
 */
void game_play();


void game_to_title_screen();

void game_start();

void game_to_pause_menu();

void game_resume_from_paused();

void game_end();

void game_to_win_screen();

void game_to_lose_screen();

void game_restart();

void game_exit();
#endif
