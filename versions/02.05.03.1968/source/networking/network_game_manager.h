#ifndef __NETWORK_GAME_MANAGER_H__
#define __NETWORK_GAME_MANAGER_H__
#pragma once

/* ---------- types */

struct network_game_data;
struct network_machine;
struct network_player;

/* ---------- prototypes/NETWORK_GAME_MANAGER.CPP */

void network_game_invalidate(network_game_data *game);
void network_game_invalidate_machine(network_game_data *game, unsigned short machine_index);
void network_game_invalidate_player(network_player *player);
bool network_game_add_machine(network_game_data *game, network_machine *machine);
bool network_game_update_machine(network_game_data *game, network_machine *machine);
bool network_game_remove_machine(network_game_data *game, network_machine *machine);
long network_game_find_player(network_game_data *, network_player *);
bool network_game_add_player(network_game_data *game, network_player *player);
bool network_game_update_player(network_game_data *game, network_player *player);
bool network_game_remove_player(network_game_data *game, network_player *player);
bool network_game_create_game_objects(network_game_data *, unsigned short);
void network_game_spawn_player(network_player *player);
bool network_game_player_is_valid(network_player *player, network_game_data *game);
bool network_player_is_valid(network_player *player);

#endif // __NETWORK_GAME_MANAGER_H__
