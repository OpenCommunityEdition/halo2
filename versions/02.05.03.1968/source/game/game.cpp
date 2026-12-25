/* ---------- headers */

#include "cseries/cseries.h"
#include "game/campaign.h"
#include "game/game.h"
#include "game/game_options.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xtl.h>

/* ---------- code */

game_options const *game_options_get(void);
short game_difficulty_level_get(void);

short game_difficulty_level_get_ignore_easy(void)
{
	return MAX(game_difficulty_level_get(), _campaign_difficulty_level_normal);
}

long game_mode_get(void)
{
	return game_options_get()->game_mode;
}

bool game_is_ui_shell(void)
{
	return game_options_get()->game_mode == _game_mode_ui_shell;
}

bool game_is_multiplayer(void)
{
	return game_options_get()->game_mode == _game_mode_multiplayer;
}

bool game_is_campaign(void)
{
	return game_options_get()->game_mode == _game_mode_campaign;
}
