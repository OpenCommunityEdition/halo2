#ifndef __MAIN_RENDER_H__
#define __MAIN_RENDER_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* The names are those of Halo 3, which has one more value in the middle. */
enum e_main_pregame_frame
{
	_main_pregame_frame_none = 0,
	_main_pregame_frame_normal,
	_main_pregame_frame_loading_debug,
	_main_pregame_frame_crash_uploading,
	_main_pregame_frame_crash_done,
	_main_pregame_frame_upload,
	k_main_pregame_frame_count
};

/* ---------- prototypes */

void main_render(real);
void main_render_pregame(void);

/* ---------- globals */

extern bool debug_render_freeze;
extern bool debug_render_horizontal_splitscreen;
extern bool debug_force_all_player_views_to_default_player;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void main_render_blank_frame(long, char const *, long, long);
void main_render_game(real);

#endif // __MAIN_RENDER_H__
