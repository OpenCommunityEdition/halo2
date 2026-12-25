#ifndef __FIRST_PERSON_WEAPONS_H__
#define __FIRST_PERSON_WEAPONS_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"

/* ---------- constants */

enum
{
	MAXIMUM_NUMBER_OF_FIRST_PERSON_MODELS = 4,
	MAXIMUM_NODES_PER_FIRST_PERSON_MODEL = 64
};

/* message_type of first_person_weapon_message_from_unit */
enum
{
	_first_person_weapon_message_primary_fire = 0,
	_first_person_weapon_message_secondary_fire,
	_first_person_weapon_message_primary_misfire,
	_first_person_weapon_message_secondary_misfire,
	_first_person_weapon_message_melee,
	_first_person_weapon_message_light_on,
	_first_person_weapon_message_light_off,
	_first_person_weapon_message_shotgun_enter_reload,
	_first_person_weapon_message_shotgun_exit_reload,
	_first_person_weapon_message_reload_while_empty,
	_first_person_weapon_message_reload_while_full,
	_first_person_weapon_message_put_away,
	_first_person_weapon_message_ready,
	_first_person_weapon_message_drop,
	_first_person_weapon_message_charged,
	_first_person_weapon_message_overheating,
	_first_person_weapon_message_overheating_super_recoil,
	_first_person_weapon_message_throw_grenade,
	NUMBER_OF_FIRST_PERSON_WEAPON_MESSAGES
};

/* ---------- forward declarations */

enum string_id;
struct object_marker;
class c_model_animation;
enum e_unit_messages;
enum e_player_character_type;

/* ---------- types */

struct render_first_person_model
{
	long render_model_index;
	long object_index;
	unsigned long flags;
	real_matrix4x3 node_matrices[MAXIMUM_NODES_PER_FIRST_PERSON_MODEL];
};

/* ---------- prototypes */

long first_person_weapon_get_user_index(long weapon_index);
short first_person_weapon_get_markers_by_string_id_render(long weapon_index, string_id name, object_marker *markers, short maximum_marker_count);
bool first_person_weapon_adjust_light(long object_index, string_id marker_name, real_point3d *position, real_vector3d *forward, real_vector3d *up);
short first_person_weapon_get_markers_by_string_id(long weapon_index, string_id name, object_marker *markers, short maximum_marker_count);
long first_person_weapon_build_models(long user_index, long first_person_object_index, long maximum_model_count, render_first_person_model *models);
void first_person_weapons_update(void);
void first_person_weapons_initialize(void);
void first_person_weapons_initialize_for_new_map(void);
void first_person_weapons_dispose_from_old_map(void);
void first_person_weapons_dispose(void);

/* ---------- globals */

extern bool debug_first_person_models;
extern bool debug_first_person_hide_ammo;
extern bool debug_first_person_hide_base;
extern bool debug_first_person_hide_jitter;
extern bool debug_first_person_hide_movement;
extern bool debug_first_person_hide_overlay;
extern bool debug_first_person_hide_pitch_turn;
extern bool debug_first_person_weapons;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct animation;
struct real_matrix4x3;
union real_point3d;
union real_vector3d;

long first_person_weapon_get_weapon_index(long);
bool first_person_weapon_is_visible(long);
void first_person_weapon_message_from_unit(long unit_index, short message_type);
void first_person_weapon_message_from_weapon(long weapon_index, short message_type);
void first_person_weapon_center_flashlight(long unit_index, real_point3d *position, real_vector3d *forward, real_vector3d *up);
real_matrix4x3 *first_person_weapon_get_node_matrix(long local_player_index, short node_index);
bool first_person_weapon_has_melee_combo(long);
bool weapon_has_first_person_melee_combo(long);
animation const *weapon_get_first_person_animation(long, long, long *);
short weapon_get_first_person_animation_time(long weapon_index, long mode, short animation_type, short shotgun_reload_type);

#endif // __FIRST_PERSON_WEAPONS_H__
