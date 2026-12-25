#ifndef __HUD_WEAPON_H__
#define __HUD_WEAPON_H__
#pragma once

/* ---------- types */

struct rasterizer_screen_effect_parameters;
struct weapon_definition;
struct weapon_interface_state;

/* ---------- prototypes/HUD_WEAPON.CPP */

void hud_initialize_weapon_interface(void);
void hud_initialize_weapon_interface_for_new_map(void);
void hud_dispose_weapon_interface_from_old_map(void);
void hud_dispose_weapon_interface(void);
void hud_fix_weapon_data(long old_local_player_index, long new_local_player_index);
void hud_build_weapon_state(long, long *, weapon_definition **, weapon_interface_state *, long *, bool *);
void hud_update_weapon(long);
void hud_render_weapon_interface(long player);
void scripted_hud_show_crosshair(bool show);
void scripted_hud_show_ammo(bool show);
bool hud_build_weapon_screen_effect(long, rasterizer_screen_effect_parameters *);

#endif // __HUD_WEAPON_H__
