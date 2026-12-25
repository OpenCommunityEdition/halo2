#ifndef __GAME_PREFERENCES_H__
#define __GAME_PREFERENCES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

enum e_controller_index;
enum e_language;
enum e_main_menu_item;
enum e_map_id;
enum e_network_game_hopper;
enum e_xbox_live_main_menu_item;
struct file_last_modification_date;
struct game_variant;
struct s_network_bandwidth_persistent_data;

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct global_preferences;

global_preferences *global_preferences_get(void);
void global_preferences_write(void);

#endif // __GAME_PREFERENCES_H__
