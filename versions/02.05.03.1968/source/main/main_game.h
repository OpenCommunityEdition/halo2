#ifndef __MAIN_GAME_H__
#define __MAIN_GAME_H__
#pragma once

/* ---------- forward declarations */

struct game_options;

/* ---------- prototypes */

struct network_player;

void main_game_initialize(void);
void main_game_launch_default(void);
void main_game_reset_map(void);
void main_game_change(long, game_options const *);
void main_game_change_abort(void);
void main_game_change_update(void);
void main_game_goto_next_level(void);
bool main_game_load_map(long, game_options const *);
void main_game_unload(void);
char const *main_game_loaded_map_name(void);
void main_game_launch_set_map_name(char const *map_name);
void main_game_launch_set_difficulty(long difficulty);
void main_game_launch_set_coop_player_count(long coop_player_count);
void main_game_launch_set_multiplayer_splitscreen_count(long splitscreen_count);
void main_game_launch_set_multiplayer_variant(char const *variant_name);
void main_game_launch_legacy(char const *map_name);
void main_game_launch(char const *map_name);
void main_game_load_from_core_name(char const *core_name);
void main_game_load_from_core(void);
bool main_game_change_immediate(long, game_options const *, unsigned short, network_player *);
bool main_game_change_in_progress(void);

/* ---------- globals */

extern bool debug_load_panic_to_main_menu;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void main_game_unload_map(game_options const *);
bool main_game_loaded(void);
void main_game_halt(void);
void main_menu_launch_pregame(void);

#endif // __MAIN_GAME_H__
