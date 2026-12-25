/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actor_combat.h"
#include "ai/actor_firing_position.h"
#include "ai/actor_looking.h"
#include "ai/actor_moving.h"
#include "ai/actor_moving_flying_vehicle_obstacle_avoidance.h"
#include "ai/actor_moving_vehicle_directional_ground.h"
#include "ai/actor_moving_vehicle_nondirectional_flying.h"
#include "ai/actor_moving_vehicle_nondirectional_ground.h"
#include "ai/actor_perception.h"
#include "ai/actor_structures.h"
#include "ai/actor_types.h"
#include "ai/actors.h"
#include "ai/ai.h"
#include "ai/ai_debug.h"
#include "ai/ai_hint_constants.h"
#include "ai/ai_orders.h"
#include "ai/ai_profile.h"
#include "ai/ai_script.h"
#include "ai/behavior.h"
#include "ai/behavior_misc.h"
#include "ai/character_definitions.h"
#include "ai/cl_engine.h"
#include "ai/clump.h"
#include "ai/firing_positions.h"
#include "ai/joint_behavior.h"
#include "ai/path.h"
#include "ai/path_obstacle_avoidance.h"
#include "ai/path_obstacles.h"
#include "ai/props.h"
#include "ai/sector.h"
#include "ai/sector_geometry.h"
#include "ai/squads.h"
#include "ai/zone.h"
#include "cache/cache_file_dynamic.h"
#include "cache/cache_files.h"
#include "camera/director.h"
#include "camera/observer.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "editor/editor_stubs.h"
#include "game/game.h"
#include "game/game_allegiance.h"
#include "game/game_time.h"
#include "game/player_control.h"
#include "game/players.h"
#include "hs/hs_scenario_definitions.h"
#include "interface/interface.h"
#include "main/console.h"
#include "math/color_math.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "objects/damage.h"
#include "objects/object_types.h"
#include "objects/objects.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/collision_usage.h"
#include "physics/collisions.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/rasterizer_text.h"
#include "render/old_render_debug.h"
#include "render/render_debug.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "text/draw_string.h"
#include "units/biped_definitions.h"
#include "units/bipeds.h"
#include "units/dialogue_definitions.h"
#include "units/unit_control.h"
#include "units/unit_definitions.h"
#include "units/unit_dialogue.h"
#include "units/units.h"

/* the original is compiled without optimizations */
#pragma optimize("", off)

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\ai\\ai_debug.cpp"

enum
{
	MAXIMUM_PATH_DEBUG_STORAGE = 1
};

/* ---------- prototypes */

void ai_debug_path_storage_update(void);
void ai_debug_clear_storage(void);
void ai_debug_select_zone(long zone_index);
real_point3d *ai_debug_drawstack_offset(real height);
void ai_debug_lineofsight_reset(void);
void ai_debug_idle_look_clear(long actor_index);
long ai_debug_lineofsight_storeray(short p0_index, short p1_index);
void ai_debug_render_lineoffire(void);
void ai_debug_render_ballistic_lineoffire(void);
void ai_debug_render_sector_bsps(void);
void ai_debug_render_lineofsight(void);
short ai_debug_lineofsight_findpoint(real_point3d const *point, short cluster_index);

/*P*/
path_debug_storage *ai_debug_get_last_path(long actor_index);
void ai_debug_teleport_to(char const *encounter_name);
void ai_debug_string(char const *string, short tab_count, short const *tabs, real_argb_color const *color);
void ai_debug_render_sector(pathfinding_data const *pf_data, long sector_index, real offset, real_argb_color const *color);
bool ai_debug_highlight_cluster(short index, real_argb_color const **highlight_color);
char *ai_describe_actor(long actor_index, long unit_index, bool include_squad, char *buffer, long bufsize);
void ai_debug_render_aiming_validity(void);
void ai_debug_communication_toggle_bits(long name_count, char const **names, unsigned long *flags, unsigned long vector_size, short (*lookup)(char const *name));
void ai_debug_idle_look_addprop(long prop_index, real distance);
void ai_debug_render_clumps(void);
void ai_debug_render_decisions(void);
void ai_debug_render_links(void);
void ai_debug_render_sectors(void);
void ai_debug_render_sector_link_errors(void);
void ai_debug_render_intersection_links(void);
void ai_debug_render_non_walkable_sectors(void);
void ai_debug_render_orders(void);
void ai_debug_tracking_data(void);
void debug_combat_status(void);
void debug_render_joint_behaviors(void);
void render_command_scripts_helper(actor_datum *actor, long cs_index);
void render_command_scripts(void);

/* ---------- globals */

real global_ai_debug_drawstack_height;
real_point3d global_ai_debug_drawstack_last_position;
real_point3d global_ai_debug_drawstack_next_position;
ai_debug_state ai_debug;
actor_debug_info *actor_debug_array = NULL;
path_debug_storage *actor_path_debug_array = NULL;

#define DEGREES_TO_RADIANS(degrees) ((degrees) * 0.0174532925f)
short global_ai_debug_string_position;
long global_ai_debug_firing_position_color_count = NONE;

static char const *joint_status_names[k_joint_status_count] = { "Pending", "Started", "Finished", "Cancelled" };

static real_argb_color const global_ai_debug_firing_position_colors[] =
{
	{ 1.0f, 1.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 1.0f, 1.0f },
	{ 1.0f, 1.0f, 0.5f, 0.0f },
	{ 1.0f, 0.0f, 1.0f, 0.5f },
	{ 1.0f, 0.5f, 0.0f, 1.0f },
	{ 1.0f, 1.0f, 0.0f, 0.5f },
	{ 1.0f, 0.5f, 1.0f, 0.0f },
	{ 1.0f, 0.0f, 0.5f, 1.0f },
	{ 1.0f, 0.5f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 0.5f, 0.0f },
	{ 1.0f, 0.0f, 0.0f, 0.5f },
	{ 1.0f, 1.0f, 1.0f, 0.5f },
	{ 1.0f, 1.0f, 0.5f, 1.0f },
	{ 1.0f, 0.5f, 1.0f, 1.0f },
	{ 1.0f, 0.5f, 0.5f, 0.0f },
	{ 1.0f, 0.0f, 0.5f, 0.5f },
	{ 1.0f, 0.5f, 0.0f, 0.5f }
};

static firing_position global_debug_firing_positions[MAXIMUM_FIRING_POSITIONS_PER_ZONE];


/* ---------- code */

void ai_debug_initialize(void)
{
	csmemset(&ai_debug, 0, sizeof(ai_debug));
	ai_debug.selected_actor_index = NONE;
	ai_debug.selected_clump_index = NONE;
	ai_debug.selected_squad_index = NONE;
	ai_debug.selected_zone_index = NONE;
	ai_debug.render_link_specific = NONE;
	ai_debug.current_render_id = 1;
	ai_debug.render = true;
	ai_debug.render_sectors_max = NONE;
	ai_debug.render_sectors_min = NONE;
	ai_debug.break_on_vocalization = (string_id)NONE;

	if (actor_debug_array == NULL)
	{
		actor_debug_array = (actor_debug_info *)match_malloc(THIS_FILE, 222, sizeof(actor_debug_info) * MAXIMUM_ACTORS_PER_MAP);
	}

	if (actor_path_debug_array == NULL)
	{
		actor_path_debug_array = (path_debug_storage *)match_malloc(THIS_FILE, 227, sizeof(path_debug_storage) * MAXIMUM_PATH_DEBUG_STORAGE);
	}

	match_assert(THIS_FILE, 230, actor_debug_array && actor_path_debug_array);
}

void ai_debug_dispose(void)
{
	if (actor_debug_array != NULL)
	{
		match_free(THIS_FILE, 240, actor_debug_array);
		actor_debug_array = NULL;
	}
	if (actor_path_debug_array != NULL)
	{
		match_free(THIS_FILE, 246, actor_path_debug_array);
		actor_path_debug_array = NULL;
	}
}

void ai_debug_initialize_for_new_map(long game_state_proc_flags)
{
	long squad_index = squad_get_by_name(ai_debug.selected_squad_name);
	ai_debug_clear_storage();
	ai_debug_select_actor(squad_index, NONE);
}

void ai_debug_dispose_from_old_map(void)
{
	scenario *scenario = global_scenario_try_and_get();

	if (scenario == NULL || ai_debug.selected_squad_index == NONE)
	{
		csstrnzcpy(ai_debug.selected_squad_name, "", sizeof(ai_debug.selected_squad_name));
	}
	else
	{
		squad_definition *squad_definition = TAG_BLOCK_GET_ELEMENT(&scenario->ai_squads, DATUM_INDEX_TO_ABSOLUTE_INDEX(ai_debug.selected_squad_index), struct squad_definition);

		csstrnzcpy(ai_debug.selected_squad_name, squad_definition->name, sizeof(ai_debug.selected_squad_name));
	}
}

void ai_debug_clear_storage(void)
{
	match_assert(THIS_FILE, 285, actor_debug_array);
	csmemset(actor_debug_array, 0, sizeof(actor_debug_info) * MAXIMUM_ACTORS_PER_MAP);
	match_assert(THIS_FILE, 288, actor_path_debug_array);
	csmemset(actor_path_debug_array, 0, sizeof(path_debug_storage) * MAXIMUM_PATH_DEBUG_STORAGE);
}

void ai_debug_actor_deleted(long actor_index)
{
	for (short path_index = 0; path_index < MAXIMUM_PATH_DEBUG_STORAGE; path_index++)
	{
		path_debug_storage *path = &actor_path_debug_array[path_index];
		if (path->valid && path->actor_index == actor_index)
		{
			path->valid = false;
		}
	}
}

path_debug_storage *ai_debug_get_path_storage(long actor_index)
{
	short path_index;
	path_debug_storage *found_path = NULL;
	short found_path_index = NONE;

	for (path_index = 0; path_index < MAXIMUM_PATH_DEBUG_STORAGE; path_index++)
	{
		path_debug_storage const *path = &actor_path_debug_array[path_index];
		if (path->actor_index == actor_index && !path->failure)
		{
			found_path_index = path_index;
			break;
		}
		if (found_path_index == NONE && !path->valid)
		{
			found_path_index = path_index;
		}
	}

	if (found_path_index == NONE)
	{
		short best_path_index = NONE;
		long best_path_time = LONG_MAX;

		for (path_index = 0; path_index < MAXIMUM_PATH_DEBUG_STORAGE; path_index++)
		{
			path_debug_storage const *path = &actor_path_debug_array[path_index];
			match_assert(THIS_FILE, 376, path->valid);
			if (path->path_time < best_path_time)
			{
				best_path_time = path->path_time;
				best_path_index = path_index;
			}
		}

		found_path_index = best_path_index;
	}

	if (found_path_index != NONE)
	{
		found_path = &actor_path_debug_array[found_path_index];
		csmemset(found_path, 0, sizeof(path_debug_storage));
		found_path->valid = true;
		found_path->actor_index = actor_index;
		found_path->path_time = game_time_get();
	}

	return found_path;
}

void ai_debug_select_squad(long squad_index)
{
	if (ai_debug.selected_squad_index != squad_index)
	{
		ai_debug.selected_squad_index = squad_index;
		ai_debug_select_actor(squad_index, NONE);
	}
}

void ai_debug_select_zone(long zone_index)
{
	if (ai_debug.selected_zone_index != zone_index)
	{
		ai_debug.selected_zone_index = zone_index;
	}
}

void ai_debug_select_actor(long squad_index, long actor_index)
{
	if (ai_debug.selected_squad_index != squad_index || ai_debug.selected_actor_index != actor_index)
	{
		ai_debug_select_squad(squad_index);
		ai_debug_select_zone(NONE);
		ai_debug.selected_actor_index = actor_index;
		ai_debug.selected_clump_index = NONE;

		if (actor_index != NONE)
		{
			actor_datum *actor = actor_try_and_get(actor_index);
			if (actor != NULL)
			{
				ai_debug.selected_clump_index = actor->meta.clump_index;
			}
		}

		ai_debug.refreshed_prop_index = NONE;
		ai_debug.firing_position_context_valid = false;
		for (short firing_position_index = 0; firing_position_index < MAXIMUM_FIRING_POSITIONS_PER_ZONE; firing_position_index++)
		{
			ai_debug.firing_positions[firing_position_index].evaluated = false;
		}

		ai_debug_idle_look_clear(actor_index);
	}
}

void ai_debug_change_selected_squad(bool search_forwards)
{
	long squad_index = search_forwards
		? data_next_index(squad_data, ai_debug.selected_squad_index)
		: data_previous_index(squad_data, ai_debug.selected_squad_index);
	squad_datum *squad = (squad_datum *)datum_try_and_get(squad_data, squad_index);

	if (squad == NULL)
	{
		console_printf("no more squads");
		ai_debug_select_squad(NONE);
	}
	else
	{
		squad_definition *squad_definition = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_squads, DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_index), struct squad_definition);
		char bsp_label[256];
		if (TEST_FLAG(squad_definition->flags, _squad_3d_firing_positions_bit))
		{
			csstrnzcpy(bsp_label, "3d-positions", sizeof(bsp_label));
		}
		else
		{
			char bsp_index_string[256];
			if (squad_get_runtime_structure_bsp_reference_index(squad_index) == NONE)
			{
				csstrnzcpy(bsp_index_string, "NONE", sizeof(bsp_index_string));
			}
			else
			{
				csnzprintf(bsp_index_string, sizeof(bsp_index_string), "%d", squad_get_runtime_structure_bsp_reference_index(squad_index));
			}
			csnzprintf(bsp_label, sizeof(bsp_label), "bsp %s", bsp_index_string);
		}

		console_printf("squad %s [%s %s] (%d actors)", squad_definition->name, TEST_FLAG(squad->flags, _squad_runtime_active_bit) ? "active" : "inactive", bsp_label, squad->current_count);
		ai_debug_select_squad(squad_index);
	}
}

void ai_debug_change_selected_actor(bool search_forwards)
{
	squad_datum *squad = (squad_datum *)datum_try_and_get(squad_data, ai_debug.selected_squad_index);
	if (squad == NULL)
	{
		console_printf("no squad selected (use F2/F3)");
		ai_debug_select_actor(NONE, NONE);
	}
	else
	{
		squad_actor_iterator iterator;
		actor_datum *actor; /* an original bug: not set when searching backwards, so the test below reads an uninitialized pointer */
		short index_in_squad = 0;
		squad_actor_iterator_new(&iterator, ai_debug.selected_squad_index);

		if (ai_debug.selected_actor_index != NONE)
		{
			while (squad_actor_iterator_next(&iterator) != NULL && iterator.index != ai_debug.selected_actor_index)
			{
				index_in_squad++;
			}
		}

		if (search_forwards)
		{
			actor = squad_actor_iterator_next(&iterator);
			index_in_squad++;
		}

		if (actor != NULL)
		{
			ai_describe_actor(iterator.index, NONE, true, temporary, sizeof(temporary));
			console_printf("actor %d/%d: %s", index_in_squad + 1, squad->current_count, temporary);
			ai_debug_select_actor(ai_debug.selected_squad_index, iterator.index);
		}
		else
		{
			console_printf("no more actors");
			ai_debug_select_actor(ai_debug.selected_squad_index, NONE);
		}
	}
}

void ai_debug_path_storage_update(void)
{
	for (short path_index = 0; path_index < MAXIMUM_PATH_DEBUG_STORAGE; path_index++)
	{
		path_debug_storage *path = &actor_path_debug_array[path_index];
		if (path->valid && path->failure)
		{
			for (short other_path_index = path_index + 1; other_path_index < MAXIMUM_PATH_DEBUG_STORAGE; other_path_index++)
			{
				path_debug_storage *other_path = &actor_path_debug_array[other_path_index];
				if (other_path->valid && other_path->failure)
				{
					if (other_path->actor_index == path->actor_index
						&& ai_distance_squared3d(&path->path_state.input.start_point, &other_path->path_state.input.start_point) < 0.09f
						&& path->path_state.destination_valid == other_path->path_state.destination_valid
						&& (!path->path_state.destination_valid || ai_distance_squared3d(&path->path_state.destination.point, &other_path->path_state.destination.point) < 0.09f))
					{
						if (path->path_time < other_path->path_time)
						{
							path->valid = false;
							break;
						}
						else
						{
							other_path->valid = false;
						}
					}
				}
			}
		}
	}
}

void ai_debug_update(void)
{
	if (ai_debug.render_lineofsight)
	{
		ai_debug_lineofsight_reset();
	}

	if (ai_debug.path_enable)
	{
		if (!ai_debug.path_start_freeze)
		{
			long unit_index = players_user_is_active(players_first_active_user())
				? player_get(player_index_from_user_index(players_first_active_user()))->unit_index
				: NONE;

			if (unit_index != NONE)
			{
				biped_datum *biped = (biped_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);

				if (biped != NULL)
				{
					long start_surface_index;
					long start_object_index;
					real_point3d start_point;
					long start_sector_index;
					unsigned long start_bsp_reference;

					biped_find_pathfinding_location(unit_index, &start_surface_index, &start_sector_index, &start_point, &start_object_index, &start_bsp_reference);

					if (start_surface_index != NONE)
					{
						ai_point3d_new(&start_point, start_object_index, start_bsp_reference, &ai_debug.path_start_point);
						ai_debug.path_start_surface_index = start_surface_index;
						ai_debug.path_start_sector_index = start_sector_index;
						ai_debug.path_start_unit_index = unit_index;
						ai_debug.path_start_valid = true;
					}
				}
			}
			else
			{
				ai_debug.path_start_valid = false;
			}
		}

		if (!ai_debug.path_end_freeze)
		{
			s_observer_result const *camera = observer_get_camera(0);

			if (camera != NULL)
			{
				collision_result collision;
				real_vector3d collision_vector;

				ai_profile.meters[_ai_meter_collision_vector].current_count += 1;
				collision_log_begin_user(THIS_FILE, 512, _collision_user_debugging);

				scale_vector3d(global_down3d, 1000.0f, &collision_vector);
				collision.object_index = NONE;

				if (collision_test_vector(
						FLAG(_collision_test_front_facing_surfaces_bit) |
							FLAG(_collision_test_structure_bit) |
							FLAG(_collision_test_instanced_geometry_bit) |
							FLAG(_collision_test_objects_bit) |
							FLAG(_collision_test_ignore_nonpathfindable_objects_bit),
						&camera->position, &collision_vector, NONE, NONE, &collision))
				{
					ai_debug.path_destination_valid = true;
					ai_point3d_new(&collision.point, collision.object_index, collision.bsp_reference, &ai_debug.path_destination.point);
					match_assert(THIS_FILE, 533, (collision.type != _collision_result_structure) || (collision.object_index==NONE));
					ai_debug.path_destination.sector_index = collision_surface_get_sector(collision.surface_index, collision.instanced_geometry_instance_index, collision.object_index, collision.bsp_reference, &collision.point);
					ai_debug.path_destination.target_radius = 0.0f;
				}

				collision_log_end_user(THIS_FILE, 544);
			}
		}

		if (ai_debug.path_start_valid)
		{
			path_input input;
			special_movement movement;

			path_input_new(&input, 0.2f, false, ai_debug.path_start_unit_index, 0.0f);
			path_input_set_start(&input, &ai_debug.path_start_point, ai_debug.path_start_sector_index);

			if (ai_debug.path_maximum_radius > 0.0f)
			{
				path_input_set_search_bounds(&input, ai_debug.path_maximum_radius);
			}

			if (ai_debug.path_attractor)
			{
				long unit_index = players_user_is_active(players_first_active_user())
					? player_get(player_index_from_user_index(players_first_active_user()))->unit_index
					: NONE;

				if (unit_index != NONE)
				{
					real_point3d origin;

					object_get_origin(unit_index, &origin);
					path_input_set_attractor(&input, &origin,
						ai_debug.path_attractor_radius == 0.0f ? 8.0f : ai_debug.path_attractor_radius, NONE,
						ai_debug.path_attractor_weight == 0.0f ? 20.0f : ai_debug.path_attractor_weight, true);
				}
			}

			match_assert(THIS_FILE, 586, k_hint_type_count < 32);
			movement.flags = 0xff;
			movement.jump_height_flags = 0x3f;
			movement.jump_infinite = true;
			movement.hint_type_flags = 0xffff;
			movement.ignore_size = 1;
			movement.swipable_size = 0;
			movement.leapable_size_min = 0;
			movement.leapable_size_max = 0;
			movement.ignored_obstacle_object_index = NONE;

			ai_debug.path.error_info.error_stage = 0;
			ai_debug.path.error_info.num_thresholds = 0;
			path_state_new(&input, &ai_debug.path_state, &ai_debug.path.error_info, &ai_debug.path_debug, &movement);

			if (ai_debug.path_destination_valid && !ai_debug.path_flood)
			{
				path_state_destination(&ai_debug.path_state, &ai_debug.path_destination.point, ai_debug.path_destination.sector_index, ai_debug.path_accept_radius);
			}

			path_state_find(&ai_debug.path_state);

			if (ai_debug.path_destination_valid && ai_debug.path_flood)
			{
				path_state_destination(&ai_debug.path_state, &ai_debug.path_destination.point, ai_debug.path_destination.sector_index, ai_debug.path_accept_radius);
			}

			ai_debug.path_state.force_destructible = ai_debug.path_destructible;
			path_state_build_path(NONE, &ai_debug.path_state, &ai_debug.path);
			ai_debug.path_state_valid = true;
			ai_debug.path_debug.valid = true;
			ai_debug.path_debug.path_time = game_time_get();
			ai_debug.path_debug.actor_index = NONE;
		}
	}

	if (ai_debug.fix_defending_guard_firing_positions && dynamic_cache_file_open())
	{
		long count = 0;

		console_printf("updated all %d squads' guard positions. glory!", count);
		ai_debug.fix_defending_guard_firing_positions = false;
	}

	if (ai_debug.fix_actor_variants && dynamic_cache_file_open())
	{
		scenario *scenario = global_scenario_get();
		long count = 0;

		for (short squad_index = 0; squad_index < scenario->ai_squads.count; squad_index++)
		{
			squad_definition *squad = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_squads, DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_index), squad_definition);

			for (short location_index = 0; location_index < squad->starting_locations.count; location_index++)
			{
				actor_starting_location_definition *location = TAG_BLOCK_GET_ELEMENT(&squad->starting_locations, location_index, actor_starting_location_definition);

				location->character_palette_index = NONE;
				count++;
			}
		}

		console_printf("reset the actor variant in all %d starting locations. glory!", count);
		ai_debug.fix_actor_variants = false;
	}

	ai_debug_sound_point_set();
	ai_debug_path_storage_update();
}

void ai_debug_sound_point_set(void)
{
}

void ai_debug_drawstack_setup(real_point3d const *drawstack_base)
{
	s_observer_result const *camera = observer_get_camera(0);
	global_ai_debug_drawstack_last_position = *drawstack_base;
	global_ai_debug_drawstack_next_position = global_ai_debug_drawstack_last_position;

	if (camera != NULL)
	{
		real_vector3d vector_to_stack;
		vector_from_points3d(&global_ai_debug_drawstack_last_position, &camera->position, &vector_to_stack);
		global_ai_debug_drawstack_height = magnitude3d(&vector_to_stack) / 40.0f;
	}
	else
	{
		global_ai_debug_drawstack_height = 0.05f;
	}
}

real_point3d *ai_debug_drawstack(void)
{
	global_ai_debug_drawstack_last_position = global_ai_debug_drawstack_next_position;
	point_from_line3d(&global_ai_debug_drawstack_last_position, global_up3d, global_ai_debug_drawstack_height, &global_ai_debug_drawstack_next_position);
	return &global_ai_debug_drawstack_last_position;
}

real_point3d *ai_debug_drawstack_offset(real height)
{
	global_ai_debug_drawstack_last_position = global_ai_debug_drawstack_next_position;
	global_ai_debug_drawstack_next_position.z += height;
	return &global_ai_debug_drawstack_last_position;
}

void ai_debug_lineoffire_new(real_point3d *origin, real_vector3d *vector)
{
	ai_debug.lineoffire_valid = true;
	ai_debug.lineoffire_success = false;
	ai_debug.lineoffire_origin = *origin;
	ai_debug.lineoffire_vector = *vector;
	ai_debug.lineoffire_numpills = 0;
}

void ai_debug_lineoffire_addpill(real_point3d *base, real_vector3d *directedheight, real width, bool hit)
{
	match_assert(THIS_FILE, 4010, ai_debug.lineoffire_valid);
	if (ai_debug.lineoffire_numpills < MAXIMUM_LINEOFFIRE_PILLS)
	{
		ai_debug.lineoffire_pillhit[ai_debug.lineoffire_numpills] = hit;
		ai_debug.lineoffire_pillbase[ai_debug.lineoffire_numpills] = *base;
		ai_debug.lineoffire_pilldirectedheight[ai_debug.lineoffire_numpills] = *directedheight;
		ai_debug.lineoffire_pillwidth[ai_debug.lineoffire_numpills] = width;
		ai_debug.lineoffire_numpills++;
	}
}

void ai_debug_lineoffire_success(bool success)
{
	ai_debug.lineoffire_success = success;
}

void ai_debug_render_lineoffire(void)
{
	if (ai_debug.lineoffire_valid)
	{
		real_point3d endpt;
		long itr;

		point_from_line3d(&ai_debug.lineoffire_origin, &ai_debug.lineoffire_vector, 1.0f, &endpt);
		render_debug_line(true, &ai_debug.lineoffire_origin, &endpt, ai_debug.lineoffire_success ? global_real_argb_green : global_real_argb_red);

		for (itr = 0; itr < ai_debug.lineoffire_numpills; itr++)
		{
			render_debug_pill(true, &ai_debug.lineoffire_pillbase[itr], &ai_debug.lineoffire_pilldirectedheight[itr], ai_debug.lineoffire_pillwidth[itr],
				ai_debug.lineoffire_pillhit[itr] ? global_real_argb_red : global_real_argb_blue);
		}
	}
}

void ai_debug_render_ballistic_lineoffire(void)
{
	if (ai_debug.ballistic_valid)
	{
		short itr;

		render_debug_point(true, &ai_debug.ballistic_origin, 0.1f, global_real_argb_yellow);
		render_debug_vector(true, &ai_debug.ballistic_origin, &ai_debug.ballistic_initial_velocity, 1.0f, global_real_argb_yellow);

		for (itr = 0; itr < ai_debug.ballistic_numpills; itr++)
		{
			render_debug_pill(true, &ai_debug.ballistic_pillbase[itr], &ai_debug.ballistic_pilldirectedheight[itr], ai_debug.ballistic_pillwidth[itr], global_real_argb_blue);
		}

		for (itr = 0; itr < ai_debug.ballistic_numpoints - 1; itr++)
		{
			real_argb_color const *color = ai_debug.ballistic_success
				? global_real_argb_green
				: (itr == ai_debug.ballistic_numpoints - 2 ? global_real_argb_orange : global_real_argb_red);
			render_debug_line(true, &ai_debug.ballistic_points[itr], &ai_debug.ballistic_points[itr + 1], color);
		}
	}
}

void ai_debug_lineofsight_reset(void)
{
	ai_debug.lineofsight_numpoints = 0;
	ai_debug.lineofsight_numrays = 0;
}

short ai_debug_lineofsight_findpoint(real_point3d const *point, short cluster_index)
{
	long index;
	for (index = 0; index < ai_debug.lineofsight_numpoints; index++)
	{
		if (ai_debug.lineofsight_pointclusters[index] == cluster_index
			&& distance_squared3d(point, &ai_debug.lineofsight_points[index]) < 0.001f * 0.001f)
		{
			break;
		}
	}

	if (index >= ai_debug.lineofsight_numpoints)
	{
		if (ai_debug.lineofsight_numpoints < MAXIMUM_LINEOFSIGHT_POINTS)
		{
			index = ai_debug.lineofsight_numpoints++;
			ai_debug.lineofsight_points[index] = *point;
			ai_debug.lineofsight_pointcounts[index] = 0;
			ai_debug.lineofsight_pointclusters[index] = cluster_index;
		}
		else
		{
			index = NONE;
			if (!ai_debug.lineofsight_overflow)
			{
				error(_error_silent, "ai_debug_lineofsight: overflowed point buffer (%d) with %d rays and counting", MAXIMUM_LINEOFSIGHT_POINTS, ai_debug.lineofsight_numrays);
				ai_debug.lineofsight_overflow = true;
			}
		}
	}

	if (index != NONE)
	{
		match_assert(THIS_FILE, 4146, index <= SHORT_MAX);
		ai_debug.lineofsight_pointcounts[index] += 1;
	}

	return (short)index;
}

long ai_debug_lineofsight_storeray(short p0_index, short p1_index)
{
	long index = NONE;
	if (p0_index != NONE && p1_index != NONE)
	{
		for (index = 0; index < ai_debug.lineofsight_numrays; index++)
		{
			if (ai_debug.lineofsight_rays[index][0] == p0_index && ai_debug.lineofsight_rays[index][1] == p1_index)
			{
				break;
			}
		}

		if (index >= ai_debug.lineofsight_numrays)
		{
			if (ai_debug.lineofsight_numrays < MAXIMUM_LINEOFSIGHT_RAYS)
			{
				index = ai_debug.lineofsight_numrays++;
				ai_debug.lineofsight_rays[index][0] = p0_index;
				ai_debug.lineofsight_rays[index][1] = p1_index;
				ai_debug.lineofsight_rays[index][2] = 0;
			}
			else
			{
				index = NONE;
				if (!ai_debug.lineofsight_overflow)
				{
					error(_error_silent, "ai_debug_lineofsight: overflowed ray buffer (%d) with %d points and counting", MAXIMUM_LINEOFSIGHT_RAYS, ai_debug.lineofsight_numpoints);
					ai_debug.lineofsight_overflow = true;
				}
			}
		}

		if (index != NONE)
		{
			ai_debug.lineofsight_rays[index][2] += 1;
		}
	}

	return index;
}

void ai_debug_lineofsight(real_point3d const *p0, short p0_cluster_index, real_point3d const *p1, short p1_cluster_index)
{
	ai_debug_lineofsight_storeray(
		ai_debug_lineofsight_findpoint(p0, p0_cluster_index),
		ai_debug_lineofsight_findpoint(p1, p1_cluster_index));
}

void ai_debug_render_lineofsight(void)
{
	long index;
	long const max_lineofsight_colors = 13;
	real_argb_color const *const *lineofsight_colors[max_lineofsight_colors] =
	{
		&global_real_argb_black,
		&global_real_argb_blue,
		&global_real_argb_lightblue,
		&global_real_argb_cyan,
		&global_real_argb_green,
		&global_real_argb_purple,
		&global_real_argb_salmon,
		&global_real_argb_pink,
		&global_real_argb_magenta,
		&global_real_argb_red,
		&global_real_argb_orange,
		&global_real_argb_yellow,
		&global_real_argb_white
	};

	for (index = 0; index < ai_debug.lineofsight_numpoints; index++)
	{
		csnzprintf(temporary, sizeof(temporary), "%d", ai_debug.lineofsight_pointcounts[index]);
		render_debug_string_at_point(&ai_debug.lineofsight_points[index], temporary,
			*lineofsight_colors[MIN(ai_debug.lineofsight_pointcounts[index], max_lineofsight_colors - 1)]);
	}

	for (index = 0; index < ai_debug.lineofsight_numrays; index++)
	{
		render_debug_line(true,
			&ai_debug.lineofsight_points[ai_debug.lineofsight_rays[index][0]],
			&ai_debug.lineofsight_points[ai_debug.lineofsight_rays[index][1]],
			*lineofsight_colors[MIN(ai_debug.lineofsight_rays[index][2], max_lineofsight_colors - 1)]);
	}
}

void ai_scripting_break_on_vocalization(string_id vocalization_name_id)
{
	ai_debug.break_on_vocalization = vocalization_name_id;
}

void ai_debug_idle_look_clear(long actor_index)
{
	ai_debug.idle_look_valid = actor_index != NONE;
	ai_debug.prop_idle_actor_index = actor_index;
	ai_debug.prop_idle_look_count = 0;
}

void ai_debug_render_sector_bsps(void)
{
	sector_bsps_debug();
}

bool ai_behavior_modification_allowed(void)
{
	bool allowed = !game_is_networked();

	return allowed;
}

path_debug_storage *ai_debug_get_last_path(long actor_index)
{
	short found_path_index = NONE;
	long found_path_time = NONE;

	for (short path_index = 0; path_index < MAXIMUM_PATH_DEBUG_STORAGE; path_index++)
	{
		path_debug_storage *path = &actor_path_debug_array[path_index];
		if (path->valid && path->actor_index == actor_index && path->path_time > found_path_time)
		{
			found_path_index = path_index;
			found_path_time = path->path_time;
		}
	}

	return found_path_index == NONE ? NULL : &actor_path_debug_array[found_path_index];
}

void ai_debug_teleport_to(char const *encounter_name)
{
}

void ai_debug_string(char const *string, short tab_count, short const *tabs, real_argb_color const *color)
{
	rectangle2d bounds;
	point2d cursor;
	bounds.x0 = 0;
	bounds.y0 = global_ai_debug_string_position;
	bounds.x1 = SHRT_MAX;
	bounds.y1 = SHRT_MAX;

	if (color == NULL)
	{
		color = global_real_argb_white;
	}

	interface_set_bitmap_text_draw_mode(0, _text_style_plain, _text_justification_left, 0, 5, 0);
	draw_string_set_color(color);
	draw_string_set_tab_stops(tabs, tab_count);
	rasterizer_draw_string(&bounds, NULL, &cursor, 0, string);
	draw_string_set_tab_stops(NULL, 0);
	global_ai_debug_string_position -= (cursor.y - bounds.y0);
}

void ai_debug_render_sector(pathfinding_data const *pf_data, long sector_index, real offset, real_argb_color const *color)
{
	sector *sector = TAG_BLOCK_GET_ELEMENT(&pf_data->sectors, sector_index, struct sector);
	long link_index = sector->first_link_index;

	do
	{
		sector_link *link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
		bool edge_reversed = link->sectors[1] == sector_index;
		real_point3d *point0 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, real_point3d);
		real_point3d *point1 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, real_point3d);
		render_debug_line_offset(true, point0, point1, color, 0.015f + offset);
		link_index = link->links[edge_reversed];
	}
	while (link_index != sector->first_link_index);
}

bool ai_debug_highlight_cluster(short index, real_argb_color const **highlight_color)
{
	bool result = false;
	return result;
}

char *ai_describe_actor(long actor_index, long unit_index, bool include_squad, char *buffer, long bufsize)
{
	char const *tag_name;
	char object_name[256];
	char actor_string[256];

	csstrnzcpy(actor_string, "", sizeof(actor_string));
	if (include_squad && actor_index != NONE)
	{
		actor_datum *actor = actor_get(actor_index);
		unit_index = actor->meta.unit_index;
		if (actor->meta.squad_index == NONE)
		{
			csstrnzcpy(actor_string, "squadless ", sizeof(actor_string));
		}
		else
		{
			squad_definition *squad_definition = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_squads, DATUM_INDEX_TO_ABSOLUTE_INDEX(actor->meta.squad_index), struct squad_definition);
			csnzprintf(actor_string, sizeof(actor_string), "%s ", squad_definition->name);
		}
	}

	tag_name = "";
	csstrnzcpy(object_name, "", sizeof(object_name));
	if (unit_index != NONE)
	{
		unit_datum *unit = unit_get(unit_index);
		unit_definition *unit_definition = unit_definition_get(unit->definition_index);
		tag_name = tag_name_strip_path(unit_definition->object.model.name);
		if (unit->object.name_index != NONE)
		{
			scenario_object_name *scenario_object_name = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->object_names, unit->object.name_index, struct scenario_object_name);
			csnzprintf(object_name, sizeof(object_name), " (%s)", scenario_object_name->name);
		}
	}

	csnzprintf(buffer, bufsize, "%s%s%s", actor_string, tag_name, object_name);
	return buffer;
}

void ai_debug_render_aiming_validity(void)
{
	if (ai_debug.aiming_validity_actor_index != ai_debug.selected_actor_index)
	{
		ai_debug.aiming_validity_actor_index = ai_debug.selected_actor_index;
		ai_debug.aiming_validity_aiming_stored = false;
		ai_debug.aiming_validity_looking_stored = false;
	}

	if (ai_debug.aiming_validity_actor_index != NONE)
	{
		actor_datum *actor = actor_get(ai_debug.aiming_validity_actor_index);
		s_observer_result const *camera = observer_get_camera(0);

		if (camera != NULL)
		{
			real_vector3d to_camera;
			vector_from_points3d(&actor->input.position.head_position, &camera->position, &to_camera);
			if (normalize3d(&to_camera) > 0.0f)
			{
				bool looking_valid;
				bool aiming_valid;
				actor_looking_test_validity(ai_debug.aiming_validity_actor_index, &to_camera, &aiming_valid, &looking_valid);
				if (aiming_valid)
				{
					ai_debug.aiming_validity_aiming_stored = true;
					ai_debug.aiming_validity_aiming_stored_vector = to_camera;
				}
				if (looking_valid)
				{
					ai_debug.aiming_validity_looking_stored = true;
					ai_debug.aiming_validity_looking_stored_vector = to_camera;
				}

				render_debug_vector(true, &actor->input.position.head_position, &to_camera, 1.0f, global_real_argb_white);
				render_debug_vector(true, &actor->input.position.head_position, &actor->input.facing_vector, 1.0f, global_real_argb_red);
			}
		}

		if (ai_debug.aiming_validity_aiming_stored)
		{
			real_point3d pos;
			point_from_line3d(&actor->input.position.head_position, global_up3d, 0.05f, &pos);
			render_debug_vector(true, &pos, &ai_debug.aiming_validity_aiming_stored_vector, 1.0f, global_real_argb_green);
		}

		if (ai_debug.aiming_validity_looking_stored)
		{
			real_point3d pos;
			point_from_line3d(&actor->input.position.head_position, global_up3d, 0.05f, &pos);
			render_debug_vector(true, &pos, &ai_debug.aiming_validity_looking_stored_vector, 1.0f, global_real_argb_blue);
		}
	}
}

void ai_debug_communication_toggle_bits(long name_count, char const **names, unsigned long *flags, unsigned long vector_size, short (*lookup)(char const *name))
{
	unsigned long temp_vector[BIT_VECTOR_SIZE_IN_LONGS(2048)];
	long index;
	short num_clear = 0;
	short num_set = 0;

	match_assert(THIS_FILE, 5320, lookup);
	match_assert(THIS_FILE, 5321, vector_size <= 2048);

	csmemset(temp_vector, 0, BIT_VECTOR_SIZE_IN_LONGS(vector_size) * sizeof(long));
	for (index = 0; index < name_count; index++)
	{
		short comm_type = lookup(names[index]);
		if (comm_type != NONE)
		{
			match_assert(THIS_FILE, 5330, (comm_type >= 0) && (comm_type < vector_size));
			BIT_VECTOR_SET_FLAG(temp_vector, comm_type, true);
		}
		else if (strcmp(names[index], "all") == 0)
		{
			csmemset(temp_vector, -1, BIT_VECTOR_SIZE_IN_LONGS(vector_size) * sizeof(long));
		}
	}

	for (index = 0; index < vector_size; index++)
	{
		if (BIT_VECTOR_TEST_FLAG(temp_vector, index))
		{
			if (BIT_VECTOR_TEST_FLAG(flags, index))
			{
				num_clear++;
			}
			else
			{
				num_set++;
			}
		}
	}

	if (num_set != 0)
	{
		bit_vector_or(vector_size, temp_vector, flags, flags);
		console_printf("set %d flags", num_set);
	}
	else if (num_clear != 0)
	{
		bit_vector_not(vector_size, temp_vector, temp_vector);
		bit_vector_and(vector_size, temp_vector, flags, flags);
		console_printf("cleared %d flags", num_clear);
	}
}

void ai_debug_idle_look_addprop(long prop_index, real distance)
{
	match_assert(THIS_FILE, 5414, ai_debug.idle_look_valid);
	if (ai_debug.prop_idle_look_count < MAXIMUM_IDLE_LOOK_PROPS)
	{
		ai_debug.prop_idle_look_indices[ai_debug.prop_idle_look_count] = prop_index;
		ai_debug.prop_idle_look_distances[ai_debug.prop_idle_look_count] = distance;
		ai_debug.prop_idle_look_count++;
	}
}

void ai_debug_render_clumps(void)
{
	actor_iterator iterator;
	actor_datum *actor;
	clump_iterator c_iterator;
	clump_datum *clump;
	real_argb_color const *cur_color;
	real_point3d stack_base;
	real_argb_color const *color_table[8] = {
		global_real_argb_red,
		global_real_argb_orange,
		global_real_argb_green,
		global_real_argb_blue,
		global_real_argb_lightblue,
		global_real_argb_green,
		global_real_argb_aqua,
		global_real_argb_darkgreen
	};

	actor_iterator_new(&iterator, true);
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		if (actor->meta.clump_index != NONE)
		{
			clump = clump_get(actor->meta.clump_index);
			if (ai_debug.render_clump_props)
			{
				if (ai_debug.selected_clump_index != NONE && DATUM_INDEX_TO_ABSOLUTE_INDEX(ai_debug.selected_clump_index) == DATUM_INDEX_TO_ABSOLUTE_INDEX(actor->meta.clump_index))
				{
					cur_color = global_real_argb_darkgreen;
				}
				else
				{
					continue;
				}
			}
			else
			{
				cur_color = color_table[clump->behavior_state % 8];
			}

			render_debug_line(true, &clump->position, &actor->input.position.head_position, cur_color);
		}
	}

	clump_iterator_new(&c_iterator);
	while ((clump = clump_iterator_next(&c_iterator)) != NULL)
	{
		if (ai_debug.render_clump_props)
		{
			if (ai_debug.selected_clump_index != NONE && DATUM_INDEX_TO_ABSOLUTE_INDEX(ai_debug.selected_clump_index) == DATUM_INDEX_TO_ABSOLUTE_INDEX(c_iterator.index))
			{
				cur_color = global_real_argb_darkgreen;
			}
			else
			{
				continue;
			}
		}
		else
		{
			cur_color = color_table[clump->behavior_state % 8];
		}

		render_debug_sphere(true, &clump->position, 0.5f, cur_color);
		point_from_line3d(&clump->position, global_up3d, 0.1f, &stack_base);
		ai_debug_drawstack_setup(&stack_base);

		render_debug_string_at_point(ai_debug_drawstack(), csnzprintf(temporary, sizeof(temporary), "State: %s", clump_state_names[clump->behavior_state]), cur_color);
		render_debug_string_at_point(ai_debug_drawstack(), csnzprintf(temporary, sizeof(temporary), "Props: %i", clump_num_props(c_iterator.index)), cur_color);
		render_debug_string_at_point(ai_debug_drawstack(), csnzprintf(temporary, sizeof(temporary), "Members: %i", clump->num_members), cur_color);
		render_debug_string_at_point(ai_debug_drawstack(), csnzprintf(temporary, sizeof(temporary), "Clump %i", c_iterator.index), cur_color);

		if (ai_debug.render_clump_props && ai_debug.selected_clump_index != NONE && DATUM_INDEX_TO_ABSOLUTE_INDEX(ai_debug.selected_clump_index) == DATUM_INDEX_TO_ABSOLUTE_INDEX(c_iterator.index))
		{
			clump_prop_iterator cp_iterator;
			clump_prop_iterator_new(&cp_iterator, c_iterator.index);
			prop_datum *prop;
			while ((prop = clump_prop_iterator_next(&cp_iterator)) != NULL)
			{
				object_datum *object = object_try_and_get(prop->object_index);
				if (object != NULL)
				{
					real_point3d origin;
					object_get_origin(prop->object_index, &origin);
					render_debug_line(true, &clump->position, &origin, color_table[prop->status % 7]);
				}
			}
		}
	}
}

void ai_debug_render_decisions(void)
{
	real_point3d drawstack_position;
	actor_iterator iterator;
	actor_iterator_new(&iterator, true);
	actor_datum *actor;
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		point_from_line3d(&actor->input.position.head_position, global_up3d, 0.1f, &drawstack_position);
		ai_debug_drawstack_setup(&drawstack_position);
		actor_debug_info *actor_debug = &actor_debug_array[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.index)];
		render_debug_string_at_point(ai_debug_drawstack(), actor_debug->actor_decisions, global_real_argb_green);
	}
}

void ai_debug_render_links(void)
{
	scenario *scenario = global_scenario_get();
	pathfinding_data *pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);
	sector_render_links(pf_data);
}

void ai_debug_render_sectors(void)
{
	scenario *scenario = global_scenario_get();
	if (global_structure_bsp_index >= scenario->ai_pathfinding_data.count)
	{
		return;
	}

	pathfinding_data *pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);

	long max = ai_debug.render_sectors_max;
	if (max == NONE)
	{
		max = pf_data->sectors.count;
	}

	long min = ai_debug.render_sectors_min;
	if (min == NONE)
	{
		min = 0;
	}

	long link_index;
	for (link_index = 0; link_index < pf_data->sector_links.count; link_index++)
	{
		sector_link *link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
		if ((link->sectors[0] >= min && link->sectors[0] <= max)
			|| (link->sectors[1] >= min && link->sectors[1] <= max))
		{
			match_assert(THIS_FILE, 5810, link->index != NONE);
			real_point3d *v0 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, real_point3d);
			real_point3d *v1 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, real_point3d);
			render_debug_line(true, v0, v1, global_real_argb_red);
		}
	}
}

void ai_debug_render_sector_link_errors(void)
{
	short num = 0;
	real_point3d *ref_array[100];
	sector_link *link_array[100];
	scenario *scenario = global_scenario_get();
	if (global_structure_bsp_index >= scenario->ai_pathfinding_data.count)
	{
		return;
	}

	pathfinding_data *pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);
	long link_index;
	for (link_index = 0; link_index < pf_data->sector_links.count && num < 100; link_index++)
	{
		sector_link *link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
		if (TEST_BIT(link->flags, _sector_link_bsp2d_creation_error)
			|| TEST_BIT(link->flags, _sector_link_topology_error)
			|| TEST_BIT(link->flags, _sector_link_chain_error))
		{
			real_point3d *v0 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, real_point3d);
			ref_array[num] = v0;
			link_array[num] = link;
			num++;
		}
	}

	for (link_index = 0; link_index < pf_data->sector_links.count && num < 100; link_index++)
	{
		bool rend = false;
		sector_link *link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
		real_point3d *p0 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, real_point3d);
		real_point3d *p1 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, real_point3d);

		for (short bbb = 0; bbb < num; bbb++)
		{
			if (link != link_array[bbb] && (distance3d(p0, ref_array[bbb]) < 20.0 || distance3d(p1, ref_array[bbb]) < 20.0))
			{
				rend = true;
				break;
			}
		}

		if (rend)
		{
			render_debug_line(true, p0, p1, global_real_argb_blue);
		}
	}

	for (short error_index = 0; error_index < num; error_index++)
	{
		sector_link *link = link_array[error_index];
		real_point3d *p0 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, real_point3d);
		real_point3d *p1 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, real_point3d);
		real_argb_color const *color;
		char const *error_name;

		if (TEST_BIT(link->flags, _sector_link_bsp2d_creation_error))
		{
			color = global_real_argb_red;
			error_name = "sector link bsp2d creation error";
		}
		else if (TEST_BIT(link->flags, _sector_link_topology_error))
		{
			color = global_real_argb_orange;
			error_name = "sector link topology error";
		}
		else if (TEST_BIT(link->flags, _sector_link_chain_error))
		{
			color = global_real_argb_green;
			error_name = "sector link chain error";
		}
		else
		{
			match_assert(THIS_FILE, 5918, FALSE);
		}

		render_debug_line(true, p0, p1, color);
		render_debug_string_at_point(p0, error_name, color);
	}
}

void ai_debug_render_intersection_links(void)
{
	scenario *scenario = global_scenario_get();
	if (global_structure_bsp_index >= scenario->ai_pathfinding_data.count)
	{
		return;
	}

	pathfinding_data *pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);

	for (long link_index = 0; link_index < pf_data->sector_links.count; link_index++)
	{
		sector_link *link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
		if (TEST_BIT(link->flags, _sector_link_intersection_edge))
		{
			real_point3d *p0 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, real_point3d);
			real_point3d *p1 = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, real_point3d);
			real_point3d midpoint;
			add_vectors3d((real_vector3d *)p0, (real_vector3d *)p1, (real_vector3d *)&midpoint);
			scale_vector3d((real_vector3d *)&midpoint, 0.5f, (real_vector3d *)&midpoint);
			render_debug_line(true, p0, p1, global_real_argb_yellow);
			render_debug_sphere(true, &midpoint, 0.01f, global_real_argb_yellow);
		}
	}
}

void ai_debug_render_non_walkable_sectors(void)
{
	scenario *scenario = global_scenario_get();
	if (global_structure_bsp_index >= scenario->ai_pathfinding_data.count)
	{
		return;
	}

	pathfinding_data *pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);

	for (long sector_index = 0; sector_index < pf_data->sectors.count; sector_index++)
	{
		sector *sector = TAG_BLOCK_GET_ELEMENT(&pf_data->sectors, sector_index, struct sector);
		if (TEST_BIT(sector->flags, _sector_floor) && !TEST_BIT(sector->flags, _sector_walkable))
		{
			sector_render_debug(sector_index, pf_data, global_real_argb_red);
		}
	}
}

void ai_debug_render_orders(void)
{
	real_point3d drawstack_position;
	actor_iterator iterator;
	actor_iterator_new(&iterator, true);

	real_argb_color const *color_table[8] = {
		global_real_argb_red,
		global_real_argb_orange,
		global_real_argb_green,
		global_real_argb_blue,
		global_real_argb_lightblue,
		global_real_argb_green,
		global_real_argb_aqua,
		global_real_argb_darkgreen
	};
	actor_datum *actor;
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		point_from_line3d(&actor->input.position.head_position, global_up3d, 0.1f, &drawstack_position);
		ai_debug_drawstack_setup(&drawstack_position);

		if (actor->meta.squad_index != NONE)
		{
			squad_datum *squad = DATUM_GET(squad_data, actor->meta.squad_index, squad_datum);
			squad_definition *def = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_squads, DATUM_INDEX_TO_ABSOLUTE_INDEX(actor->meta.squad_index), squad_definition);

			if (squad->orders_index != NONE)
			{
				orders_definition *order = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_orders, squad->orders_index, orders_definition);
				render_debug_string_at_point(ai_debug_drawstack(), order->name, color_table[actor->meta.squad_index % 8]);
			}
			else
			{
				render_debug_string_at_point(ai_debug_drawstack(), "NONE", color_table[actor->meta.squad_index % 8]);
			}

			render_debug_string_at_point(ai_debug_drawstack(), def->name, color_table[actor->meta.squad_index % 8]);
		}
		else
		{
			render_debug_string_at_point(ai_debug_drawstack(), "NONE", color_table[actor->meta.squad_index % 8]);
			render_debug_string_at_point(ai_debug_drawstack(), "NONE", color_table[actor->meta.squad_index % 8]);
		}
	}
}

void ai_debug_tracking_data(void)
{
	actor_iterator iterator;
	actor_iterator_new(&iterator, true);
	short total = 0;
	char buff[50];
	real_point3d stack_base;
	actor_datum *actor;
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		point_from_line3d(&actor->input.position.head_position, global_up3d, 0.1f, &stack_base);
		ai_debug_drawstack_setup(&stack_base);

		short track_count = 0;
		for (short track_index = 0; track_index < MAXIMUM_TRACKED_PROPS_PER_ACTOR; track_index++)
		{
			if (actor->meta.tracks[track_index] != NONE)
			{
				prop_ref_datum *pref = PROP_REF_TRY_AND_GET(actor->meta.tracks[track_index]);
				if (pref != NULL)
				{
					tracking_datum *tracking = (tracking_datum *)datum_try_and_get(tracking_data, pref->tracking_index);
					if (tracking != NULL)
					{
						track_count++;
					}
				}
			}
		}

		csnzprintf(buff, sizeof(buff), "Tracking data: %i", track_count);
		render_debug_string_at_point(ai_debug_drawstack(), buff, global_real_argb_green);
		total += track_count;
	}

	csnzprintf(buff, sizeof(buff), "Total tracking data: %i", total);
	ai_debug_string(buff, 0, NULL, global_real_argb_green);
}

void debug_combat_status(void)
{
	actor_iterator iterator;
	actor_iterator_new(&iterator, true);
	actor_datum *actor;
	real_point3d stack_base;
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		point_from_line3d(&actor->input.position.head_position, global_up3d, 0.1f, &stack_base);
		ai_debug_drawstack_setup(&stack_base);
		render_debug_string_at_point(ai_debug_drawstack(), csnzprintf(temporary, sizeof(temporary), "Combat status: %i", actor->state.combat_status), global_real_argb_green);
		render_debug_string_at_point(ai_debug_drawstack(), csnzprintf(temporary, sizeof(temporary), "Highest prop class: %i", actor->situation.highest_prop_class), global_real_argb_green);
	}
}

void debug_render_joint_behaviors(void)
{
	joint_state_iterator iterator;
	joint_state_iterator_new(&iterator);
	joint_state_datum *joint;

	while ((joint = joint_state_iterator_next(&iterator)) != NULL)
	{
		actor_datum *actor = actor_try_and_get(joint->participants[0].actor_index);
		if (actor != NULL)
		{
			real_point3d leader_origin;
			real_point3d position;
			short index;
			short current_behavior = NONE;
			for (index = 0; index <= actor->state.leaf_layer; index++)
			{
				behavior_state *bstate = &actor->state.behavior_states[index];
				if (bstate->behavior_index != NONE && bstate->joint.jindex == iterator.index)
				{
					current_behavior = bstate->behavior_index;
					break;
				}
			}

			object_get_origin(actor->meta.unit_index, &leader_origin);
			point_from_line3d(&leader_origin, global_up3d, 0.4f, &leader_origin);
			render_debug_sphere(true, &leader_origin, 0.5f, global_real_argb_green);

			point_from_line3d(&leader_origin, global_up3d, 0.2f, &position);
			ai_debug_drawstack_setup(&position);
			render_debug_string_at_point(ai_debug_drawstack(), joint_status_names[joint->status], global_real_argb_green);
			if (current_behavior != NONE)
			{
				render_debug_string_at_point(ai_debug_drawstack(), behavior_names[current_behavior], global_real_argb_green);
			}

			for (index = 1; index < MAX_JOINT_PARTICIPANTS; index++)
			{
				if (joint->participants[index].actor_index != NONE)
				{
					actor = actor_try_and_get(joint->participants[index].actor_index);
					if (actor != NULL)
					{
						object_get_origin(actor->meta.unit_index, &position);
						switch (joint->participants[index].status)
						{
						case _joint_actor_refused:
							render_debug_line(true, &leader_origin, &position, global_real_argb_black);
							break;
						case _joint_actor_undecided:
							render_debug_line(true, &leader_origin, &position, global_real_argb_darkgreen);
							break;
						case _joint_actor_accepted:
							render_debug_line(true, &leader_origin, &position, global_real_argb_green);
							break;
						}
					}
				}
			}
		}
	}
}

void render_command_scripts_helper(actor_datum *actor, long cs_index)
{
	command_script_datum *cs = DATUM_GET(command_script_data, cs_index, command_script_datum);
	if (cs->next_cs != NONE)
	{
		render_command_scripts_helper(actor, cs->next_cs);
	}

	if (cs->thread_index != NONE)
	{
		hs_script *script = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->hs_scripts, cs->script_index, hs_script);
		real_argb_color const *color;
		if (cs_index == actor->commands.active_list)
		{
			color = global_real_argb_white;
		}
		else
		{
			color = global_real_argb_grey;
		}

		char atom_buffer[202];
		if (cs->status == _cs_status_sleeping)
		{
			csstrnzcpy(atom_buffer, "(SLEEPING)", sizeof(atom_buffer));
		}
		else if (cs->status == _cs_status_finished)
		{
			csstrnzcpy(atom_buffer, "(FINISHED)", sizeof(atom_buffer));
		}
		else if (cs->status == _cs_status_failed)
		{
			csstrnzcpy(atom_buffer, "(FAILED)", sizeof(atom_buffer));
		}
		else
		{
			atom_buffer[0] = '(';
			cs_atom_string(cs_index, atom_buffer + 1, sizeof(atom_buffer) - 2);
			csstrnzcat(atom_buffer, ")", sizeof(atom_buffer));
		}

		render_debug_string_at_point(ai_debug_drawstack(), atom_buffer, color);
		render_debug_string_at_point(ai_debug_drawstack(), script->name, color);
	}
}

void render_command_scripts(void)
{
	actor_iterator iterator;
	actor_iterator_new(&iterator, false);
	actor_datum *actor;
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		if (actor->commands.first_command_script_index != NONE)
		{
			real_point3d stack_base;
			point_from_line3d(&actor->input.position.head_position, global_up3d, 0.1f, &stack_base);
			ai_debug_drawstack_setup(&stack_base);
			render_command_scripts_helper(actor, actor->commands.first_command_script_index);
		}
	}
}
