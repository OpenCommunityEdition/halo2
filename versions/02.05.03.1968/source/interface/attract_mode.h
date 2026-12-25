#ifndef __ATTRACT_MODE_H__
#define __ATTRACT_MODE_H__
#pragma once

/* ---------- headers */

#include "memory/static_arrays.h"

/* ---------- constants */

enum e_movie_type
{
	k_no_movie = NONE,
	_bink_attract_movie = 0,
	_bink_intro_movie,
	_bink_outro_movie,
	k_bink_movie_count
};

/* ---------- prototypes */

void attract_mode_reset_timer(void);
void attract_mode_start();
bool attract_mode_should_start();

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void game_end_credits_start(void);
char *attract_mode_get_localized_movie_path(short movie);

#endif // __ATTRACT_MODE_H__
