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

static void ai_debug_path_storage_update(void);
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
static short ai_debug_lineofsight_findpoint(real_point3d const *point, short cluster_index);

/* ---------- globals */

real global_ai_debug_drawstack_height;
real_point3d global_ai_debug_drawstack_last_position;
real_point3d global_ai_debug_drawstack_next_position;
ai_debug_state ai_debug;
actor_debug_info *actor_debug_array = NULL;
path_debug_storage *actor_path_debug_array = NULL;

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

static void ai_debug_path_storage_update(void)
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

static short ai_debug_lineofsight_findpoint(real_point3d const *point, short cluster_index)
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
