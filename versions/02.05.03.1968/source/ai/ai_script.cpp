/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai.h"
#include "ai/ai_debug.h"
#include "ai/ai_script.h"
#include "ai/cl_engine.h"
#include "game/game_allegiance.h"
#include "hs/object_lists.h"
#include "memory/data.h"
#include "objects/object_types.h"
#include "sound/game_sound.h"
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

/* a starting location that no scenario has: the ai of an object without an actor */
enum e_ai_count_type
{
	_ai_count_living = 0,
	_ai_count_swarm,
	_ai_count_nonswarm,
	NUMBER_OF_AI_COUNT_TYPES
};

/* ---------- types */

struct ai_vehicle_candidate
{
	long actor_index;
	real distance_squared;
	bool executing;
};

/* ---------- prototypes */

void cs_transfer_helper(long ai_index, short mode);
long cs_find_player_unit(long actor_index);
long ai_scripting_count_internal(long ai_index, short count_type, long *original_count_reference, real *strength_reference); // static, not matched yet
int __cdecl ai_scripting_vehicle_candidate_qsort(void const *p1, void const *p2);

/* ---------- code */

void ai_script_initialize(void)
{
}

void ai_script_dispose(void)
{
}

void ai_script_dispose_from_old_map(void)
{
}

void ai_scripting_attach_unit(long unit_index, long ai_index);

void ai_scripting_attach_units(long object_list_index, long ai_index)
{
	long object_list_reference_index;
	long object_index = object_list_get_first(object_list_index, &object_list_reference_index);
	while (object_index != NONE)
	{
		ai_scripting_attach_unit(object_index, ai_index);
		object_index = object_list_get_next(object_list_index, &object_list_reference_index);
	}
}

void ai_scripting_detach_unit(long unit_index);

void ai_scripting_detach_units(long object_list_index)
{
	long object_list_reference_index;
	long object_index = object_list_get_first(object_list_index, &object_list_reference_index);
	while (object_index != NONE)
	{
		ai_scripting_detach_unit(object_index);
		object_index = object_list_get_next(object_list_index, &object_list_reference_index);
	}
}

long ai_scripting_get_unit(long ai_index)
{
	return ai_scripting_get_object(ai_index);
}

long ai_scripting_get_object(long ai_index);

void ai_scripting_deselect(void)
{
#ifdef DEBUG
	if (ai_globals->ai_initialized_for_map)
	{
		ai_debug_select_actor(NONE, NONE);
	}
#endif
}

long ai_scripting_swarm_count(long ai_index)
{
	return ai_scripting_count_internal(ai_index, _ai_count_swarm, NULL, NULL);
}

long ai_scripting_nonswarm_count(long ai_index)
{
	return ai_scripting_count_internal(ai_index, _ai_count_nonswarm, NULL, NULL);
}

long ai_scripting_living_count(long ai_index)
{
	return ai_scripting_count_internal(ai_index, _ai_count_living, NULL, NULL);
}

real ai_scripting_living_fraction(long ai_index)
{
	real living_fraction = 0.0f;
	long original_count;
	long living_count = ai_scripting_count_internal(ai_index, _ai_count_living, &original_count, NULL);
	if (original_count > 0)
	{
		living_fraction = (real)living_count / (real)original_count;
	}

	return living_fraction;
}

real ai_scripting_strength(long ai_index)
{
	real strength = 0.0f;
	ai_scripting_count_internal(ai_index, _ai_count_living, NULL, &strength);
	return strength;
}

bool ai_scripting_allegiance_broken(short team1_index, short team2_index)
{
	bool result = false;

	if (team1_index != NONE && team2_index != NONE)
	{
		result = game_team_is_ally(team1_index, team2_index) && game_team_is_enemy(team1_index, team2_index);
	}

	return result;
}

int __cdecl ai_scripting_vehicle_candidate_qsort(void const *p1, void const *p2) // static, but nothing calls it yet
{
	ai_vehicle_candidate const *candidate1 = (ai_vehicle_candidate const *)p1;
	ai_vehicle_candidate const *candidate2 = (ai_vehicle_candidate const *)p2;

	if (candidate1->executing != candidate2->executing)
	{
		return candidate1->executing ? 1 : -1;
	}
	if (candidate1->distance_squared < candidate2->distance_squared)
	{
		return -1;
	}
	if (candidate1->distance_squared > candidate2->distance_squared)
	{
		return 1;
	}

	return 0;
}

void ai_scripting_reconnect(void)
{
}

void cs_transfer_replace(long ai_index)
{
	cs_transfer_helper(ai_index, _cs_transfer_replace);
}

void cs_transfer_stack(long ai_index)
{
	cs_transfer_helper(ai_index, _cs_transfer_stack);
}

void cs_transfer_queue(long ai_index)
{
	cs_transfer_helper(ai_index, _cs_transfer_queue);
}

void cs_fly_to(long point_ref)
{
	cs_fly_to2(point_ref, 0.0f);
}

void cs_fly_to2(long point_ref, real tolerance)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_fly_to;
		cs->command.ref_index = point_ref;
		cs->command.parameter1 = tolerance;
	}
}

void cs_fly_to_and_face(long point_ref, long point_ref2)
{
	cs_fly_to_and_face2(point_ref, point_ref2, 0.0f);
}

void cs_fly_to_and_face2(long point_ref, long point_ref2, real tolerance)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_fly_to_and_face;
		cs->command.ref_index = point_ref;
		cs->command.ref_index2 = point_ref2;
		cs->command.parameter1 = tolerance;
	}
}

void cs_fly_by(long point_ref)
{
	cs_fly_by2(point_ref, 0.0f);
}

void cs_fly_by2(long point_ref, real tolerance)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_fly_by;
		cs->command.ref_index = point_ref;
		cs->command.parameter1 = tolerance;
	}
}

void cs_go_to(long point_ref)
{
	cs_go_to2(point_ref, 0.0f);
}

void cs_go_to2(long point_ref, real throttle_scale)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_go_to;
		cs->command.ref_index = point_ref;
		cs->command.parameter1 = throttle_scale;
	}
}

void cs_go_by(long p1, long p2)
{
	cs_go_by2(p1, p2, 0.0f);
}

void cs_go_by2(long p1, long p2, real throttle_scale)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_go_by;
		cs->command.ref_index = p1;
		cs->command.ref_index2 = p2;
		cs->command.parameter1 = throttle_scale;
	}
}

void cs_go_to_and_face(long p1, long p2)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_go_to_and_face;
		cs->command.ref_index = p1;
		cs->command.ref_index2 = p2;
	}
}

void cs_look(bool look, long point_ref)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->look_at_target = look;
		if (look)
		{
			cs->look_target.type = _cs_target_specification_point;
			cs->look_target.index = point_ref;
		}
	}
}

void cs_look_player(bool look)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE && cs_globals.actor_index != NONE)
	{
		long actor_index = cs_globals.actor_index;
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		if (look)
		{
			long unit_index = cs_find_player_unit(actor_index);
			if (unit_index != NONE)
			{
				cs->look_at_target = true;
				cs->look_target.type = _cs_target_specification_object;
				cs->look_target.index = unit_index;
			}
			else
			{
				cs->look_at_target = false;
			}
		}
		else
		{
			cs->look_at_target = false;
		}
	}
}

void cs_look_object(bool look, long object_index)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->look_at_target = look;
		if (look)
		{
			cs->look_target.type = _cs_target_specification_object;
			cs->look_target.index = object_index;
		}
	}
}

void cs_move_in_direction(real angle, real distance, real facing)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_move_direction;
		cs->command.ref_index = NONE;
		cs->command.parameter1 = distance;
		cs->command.parameter2 = angle;

		if (abs(facing) <= 45.0f)
		{
			cs->command.atom_modifier = _ai_atom_move_direction_modifier_forward;
		}
		else if (facing > 0.0f && facing < 135.0f)
		{
			cs->command.atom_modifier = _ai_atom_move_direction_modifier_left;
		}
		else if (facing < 0.0f && facing > -135.0f)
		{
			cs->command.atom_modifier = _ai_atom_move_direction_modifier_right;
		}
		else if (abs(facing) >= 135.0f)
		{
			cs->command.atom_modifier = _ai_atom_move_direction_modifier_backward;
		}
	}
}

void cs_shoot_at_target(bool shoot)
{
	cs_shoot_at_target2(shoot, NONE);
}

void cs_shoot_at_target2(bool shoot, long object_index);

void cs_grenade(long point, short mod)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_grenade;
		cs->command.ref_index = point;
		cs->command.atom_modifier = mod;
	}
}

void cs_jump(real angle, real velocity)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_jump;
		cs->command.parameter1 = angle;
		cs->command.parameter2 = velocity;
	}
}

void cs_jump_to_point(real hor_vel, real vert_vel)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_targeted_jump;
		cs->command.parameter1 = hor_vel;
		cs->command.parameter2 = vert_vel;
	}
}

void cs_vocalize(short type)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_vocalize;
		cs->command.atom_modifier = type;
	}
}

void cs_play_sound(long sound_definition_index)
{
	cs_play_sound3(sound_definition_index, 1.0f, 1.0f);
}

void cs_play_sound2(long sound_definition_index, real blocking_fraction)
{
	cs_play_sound3(sound_definition_index, blocking_fraction, 1.0f);
}

void cs_play_sound3(long sound_definition_index, real blocking_fraction, real scale);

void cs_stop_sound(long sound_definition_index)
{
	scripted_sound_stop(sound_definition_index);
}

void cs_die(short type)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_die;
		cs->command.atom_modifier = type;
	}
}

void cs_go_to_vehicle(long vehicle_index)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_vehicle;
		cs->command.ref_index = vehicle_index;
	}
}

void cs_set_behavior(short behavior)
{
	command_script_datum *cs = NULL;
	if (cs_globals.cs_index != NONE)
	{
		cs = DATUM_GET(command_script_data, cs_globals.cs_index, command_script_datum);
		cs->command.atom_type = _ai_atom_behavior;
		cs->command.atom_modifier = behavior;
	}
}
