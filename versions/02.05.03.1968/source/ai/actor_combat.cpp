/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actor_combat.h"
#include "ai/actor_looking.h"
#include "ai/actor_moving.h"
#include "ai/actor_perception.h"
#include "ai/actors.h"
#include "ai/ai.h"
#include "ai/ai_communication.h"
#include "ai/ai_debug.h"
#include "ai/character_definitions.h"
#include "ai/props.h"
#include "cache/cache_files.h"
#include "cseries/cseries_errors.h"
#include "game/game_globals.h"
#include "game/game_time.h"
#include "game/players.h"
#include "items/projectile_definitions.h"
#include "items/projectiles.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "objects/object_types.h"
#include "objects/objects.h"
#include "physics/collisions.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"
#include "units/vehicle_definitions.h"
#include "units/vehicles.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\ai\\actor_combat.cpp"

#define ACTOR_COMBAT_FIRE_TARGET_MOVED_DISTANCE 0.5f
#define ACTOR_COMBAT_STRAFING_ENEMY_RADIUS 6.0f
#define ACTOR_COMBAT_GRENADE_TARGET_HEIGHT 0.2f
#define ACTOR_COMBAT_GUN_OFFSET_EPSILON 0.0001f

enum
{
	ACTOR_COMBAT_MINIMUM_TRIGGER_DELAY_TICKS = 2,
	ACTOR_COMBAT_SPECIAL_FIRE_DENY_ATTEMPTS = 3,
	ACTOR_COMBAT_STRAFING_MINIMUM_ENEMY_COUNT = 3,
	ACTOR_COMBAT_MANUAL_TARGET_LINE_OF_SIGHT_TICKS = 10,
	MAXIMUM_COLLATERAL_DAMAGE_ENEMY_ACTORS = 32,
	ACTOR_COMBAT_BLOCKED_COMMUNICATION_TICKS = 45,
	ACTOR_COMBAT_OUT_OF_SIGHT_TICKS = 75
};

/* ---------- prototypes */

static bool actor_combat_enable_special_fire_situation(long actor_index, short special_fire_situation);
static bool actor_combat_allow_special_fire_situation(long actor_index, short special_fire_situation);
static void actor_get_weapon_vector(long actor_index, real_vector3d *weapon_vector);
static void actor_combat_find_nearby_target(real_point3d *target_point, real miss_distance);
static void actor_start_burst(long actor_index);
static void actor_start_pause(long actor_index);
static bool actor_start_first_burst_delay(long actor_index, character_weapon_properties *weapon_properties);
static void actor_combat_get_firing_parameters(long actor_index, character_weapon_properties *weapon_properties, actor_burst_geometry **burst_geometry_reference, actor_firing_pattern **firing_pattern_reference);
static projectile_definition *actor_get_grenade_definition(short grenade_type);
static bool actor_combat_retarget_grenade(long actor_index, real_point3d const *desired_grenade_target);
static bool actor_combat_reaim_grenade(long actor_index, real_point3d const *grenade_origin);
static bool actor_combat_build_grenade_trajectory(short grenade_type, real_point3d const *grenade_origin, real velocity_max, real_point3d const *desired_impact_point, real *optional_ballistic_fraction_min, bool lob, real_vector3d *aim_vector, real *aim_speed, real *arc_time, real_vector3d *arc_initial_velocity, real *arc_acceleration);

/* ---------- code */

void actor_combat_update(long actor_index)
{
	actor_datum *actor = actor_get(actor_index);
	long weapon_index = actor_get_weapon(actor_index);
	character_weapon_properties *weapon_properties = NULL;
	weapon_definition *weapon_definition = NULL;

	if (weapon_index != NONE)
	{
		weapon_datum *weapon = weapon_get(weapon_index);

		weapon_definition = actor_get_weapon_definition(actor_index);
		weapon_properties = character_weapon_properties_get(actor_index, weapon->definition_index);
	}

	character_grenade_properties *grenade_properties = actor_grenade_properties_get(actor_index);
	short new_state = NONE;
	bool fire_at_target = false;
	bool hold_burst_start = false;
	actor_debug_info *debug_info = &actor_debug_array[DATUM_INDEX_TO_ABSOLUTE_INDEX(actor_index)];
	short firing_decision = NONE;

	if (actor->control.fire_state_timer > 0)
	{
		actor->control.fire_state_timer--;
	}

	if (actor->control.burst_disable_timer > 0)
	{
		actor->control.burst_disable_timer--;
	}

	if (actor->control.trigger_delay_timer > 0)
	{
		actor->control.trigger_delay_timer--;
	}

	if (actor->control.special_fire_delay > 0)
	{
		actor->control.special_fire_delay--;
	}

	if (actor->control.current_fire_target_type > _actor_fire_target_none)
	{
		actor->control.current_fire_target_timer++;
	}

	if (actor->control.fire_state != _actor_fire_state_bursting)
	{
		short new_fire_target_type = _actor_fire_target_none;
		bool new_target = false;

		if (actor->orders.combat.shoot_at_target)
		{
			if (actor->orders.combat.use_manual_target_point)
			{
				new_fire_target_type = _actor_fire_target_manual_point;
			}
			else if (actor->target.target_prop_index != NONE)
			{
				new_fire_target_type = _actor_fire_target_prop;
			}
		}

		if (new_fire_target_type != actor->control.current_fire_target_type)
		{
			new_target = true;
		}
		else if (new_fire_target_type == _actor_fire_target_prop)
		{
			new_target = actor->target.target_prop_index != actor->control.current_fire_target_prop_index;
		}
		else if (new_fire_target_type == _actor_fire_target_manual_point)
		{
			new_target = distance_squared3d(&actor->orders.combat.target_point, &actor->control.current_fire_target_manual_point) >
				ACTOR_COMBAT_FIRE_TARGET_MOVED_DISTANCE * ACTOR_COMBAT_FIRE_TARGET_MOVED_DISTANCE;
		}

		if (new_target)
		{
			actor->control.current_fire_target_timer = 0;
		}

		actor->control.current_fire_target_type = new_fire_target_type;

		if (new_fire_target_type == _actor_fire_target_prop)
		{
			actor->control.current_fire_target_prop_index = actor->target.target_prop_index;
			match_assert(THIS_FILE, 144, actor->control.current_fire_target_prop_index != NONE);
		}
		else if (new_fire_target_type == _actor_fire_target_manual_point)
		{
			actor->control.current_fire_target_manual_point = actor->orders.combat.target_point;
		}
	}

	actor->control.aiming_at_fire_target = false;
	actor->control.weapon_maximum_range = actor_has_ranged_weapon(actor_index) && weapon_properties ? weapon_properties->maximum_firing_range : 0.0f;

	if (actor->orders.combat.throw_grenade)
	{
		if (grenade_properties &&
			unit_get_grenade_count(actor->meta.unit_index, grenade_properties->grenade_type) == 0)
		{
			unit_add_grenade_type_to_inventory(actor->meta.unit_index, grenade_properties->grenade_type, 1);
		}

		actor_unit_control_throw_grenade(actor_index);
		ai_communication_event(_ai_communication_grenade_throwing, actor->meta.unit_index, NONE, NONE, NONE, NULL);
		fire_at_target = false;
	}
	else if (!actor_has_ranged_weapon(actor_index))
	{
		fire_at_target = false;
	}
	else if (actor->control.fire_state == _actor_fire_state_wild)
	{
		fire_at_target = true;
	}
	else if (weapon_properties)
	{
		bool weapon_linear = true;

		match_assert(THIS_FILE, 184, weapon_index != NONE);

		if (weapon_properties->special_fire_mode > _actor_special_fire_mode_none)
		{
			real special_fire_chance = weapon_properties->special_fire_chance;
			real special_fire_delay = weapon_properties->special_fire_delay;
			bool special_fire_possible = true;

			if (actor->control.fire_state == _actor_fire_state_bursting || actor->control.fire_state == _actor_fire_state_wild)
			{
				special_fire_possible = false;
			}
			else if (actor->control.special_fire_delay > 0 || actor->control.special_fire_deny_attempts > 0)
			{
				special_fire_possible = false;
			}

			if (special_fire_possible)
			{
				weapon_datum *weapon = weapon_get(weapon_index);
				weapon_definition *special_weapon_definition = weapon_definition_get(weapon->definition_index);

				special_fire_delay *= game_difficulty_get_team_value(_game_difficulty_special_fire_delay_scale, actor->meta.team_index);

				switch (weapon_properties->special_fire_mode)
				{
					case _actor_special_fire_mode_overcharge:
					special_fire_chance *= game_difficulty_get_team_value(_game_difficulty_overcharge_chance_scale, actor->meta.team_index);

					if (special_weapon_definition->weapon.triggers.count > 0)
					{
						weapon_trigger_definition *trigger = TAG_BLOCK_GET_ELEMENT(&special_weapon_definition->weapon.triggers, 0, weapon_trigger_definition);
					}
					else
					{
						special_fire_possible = false;
					}
					break;

					case _actor_special_fire_mode_secondary:
					special_fire_possible = special_weapon_definition->weapon.triggers.count > 1;
					break;
				}
			}

			if (special_fire_possible)
			{
				special_fire_possible = actor_combat_enable_special_fire_situation(actor_index, weapon_properties->special_fire_situation);
			}

			if (special_fire_possible)
			{
				real delay = _real_random_range(get_global_random_seed_address(), THIS_FILE, 238, 0.0f, 1.5f) + weapon_properties->special_fire_delay;
				real chance = _real_random(get_global_random_seed_address(), THIS_FILE, 239);

				actor->control.special_fire_delay = (short)(delay * TICKS_PER_SECOND);
				special_fire_possible = chance < weapon_properties->special_fire_chance;
			}

			if (special_fire_possible)
			{
				special_fire_possible = actor_combat_allow_special_fire_situation(actor_index, weapon_properties->special_fire_situation);
			}

			if (special_fire_possible)
			{
				if (weapon_properties->special_fire_situation == _actor_special_fire_situation_strafing)
				{
					actor->control.special_fire_deny_attempts = ACTOR_COMBAT_SPECIAL_FIRE_DENY_ATTEMPTS;
				}

				switch (weapon_properties->special_fire_mode)
				{
					case _actor_special_fire_mode_overcharge:
					actor->control.overcharging_weapon = true;
					break;

					case _actor_special_fire_mode_secondary:
					actor->control.next_burst_secondary = true;
					break;
				}
			}
		}

		if (actor->control.current_fire_target_type > _actor_fire_target_none)
		{
			if (actor->control.current_fire_target_type == _actor_fire_target_prop)
			{
				prop_ref_datum *prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);
				prop_state *state = prop_state_get(prop_ref);
				prop_view *view = prop_view_get(prop_ref);
				unsigned long const *combined_pvs;

				actor->control.current_fire_target_range = prop_ref->distance;
				actor->control.current_fire_target_position = state->center_of_mass;

				if (view)
				{
					actor->control.current_fire_target_line_of_sight = view->line_of_sight;
				}
				else if (actor->control.current_fire_target_timer % ACTOR_COMBAT_MANUAL_TARGET_LINE_OF_SIGHT_TICKS == 0)
				{
					actor->control.current_fire_target_line_of_sight = ai_test_line_of_sight(
						&actor->input.position.head_position,
						actor->input.position.body_location.cluster_index,
						&actor->control.current_fire_target_position,
						NONE,
						_ai_line_of_sight_normal,
						false,
						NONE,
						actor->input.vehicle_index != NONE,
						true);
				}

				actor->control.current_fire_target_underwater = state->underwater;
				combined_pvs = players_get_combined_pvs();
				actor->control.current_fire_target_outside_active_area = true;

				if (state->body_location.cluster_index != NONE)
				{
					actor->control.current_fire_target_outside_active_area = !BIT_VECTOR_TEST_FLAG(combined_pvs, state->body_location.cluster_index);
				}
			}
			else
			{
				match_assert(THIS_FILE, 318, actor->control.current_fire_target_type == _actor_fire_target_manual_point);

				actor->control.current_fire_target_position = actor->control.current_fire_target_manual_point;
				actor->control.current_fire_target_range = distance3d(&actor->input.position.head_position, &actor->control.current_fire_target_manual_point);
				actor->control.current_fire_target_underwater = false;
				actor->control.current_fire_target_outside_active_area = false;

				if (actor->control.current_fire_target_timer % ACTOR_COMBAT_MANUAL_TARGET_LINE_OF_SIGHT_TICKS == 0)
				{
					actor->control.current_fire_target_line_of_sight = ai_test_line_of_sight(
						&actor->input.position.head_position,
						actor->input.position.body_location.cluster_index,
						&actor->control.current_fire_target_position,
						NONE,
						_ai_line_of_sight_normal,
						false,
						NONE,
						actor->input.vehicle_index != NONE,
						true);
				}
			}

			actor->control.current_fire_target_superballistic = false;

			if (weapon_properties->weapon_super_ballistic_range > 0.0f &&
				actor->control.current_fire_target_range > weapon_properties->weapon_super_ballistic_range)
			{
				actor->control.current_fire_target_superballistic = true;
			}

			actor->control.current_fire_target_bombardment = actor->orders.combat.bombard_target &&
				weapon_properties->weapon_bombardment_range > 0.0f;

			if (!weapon_aim(
				weapon_index,
				0,
				&actor->input.position.head_position,
				&actor->control.current_fire_target_position,
				actor->control.current_fire_target_superballistic,
				&actor->control.current_fire_target_aim_vector,
				NULL,
				&actor->control.current_fire_target_distance,
				&weapon_linear))
			{
				actor->control.current_fire_target_type = _actor_fire_target_none;
			}
		}

		if (actor->control.current_fire_target_type == _actor_fire_target_none)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_no_target;
		}
		else if (actor->control.current_fire_target_outside_active_area)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_outside_active_region;
		}
		else if (!actor->orders.combat.override_firing_restrictions && actor->control.burst_disable_timer > 0)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_disabled;
		}
		else if (actor_move_animation_busy(actor_index))
		{
			fire_at_target = false;
			firing_decision = _firing_decision_animation_busy;
		}
		else if (!actor->orders.combat.override_firing_restrictions &&
			actor->input.in_midair &&
			!actor->state.flying)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_in_midair;
		}
		else if (actor->control.current_fire_target_underwater || actor->input.underwater)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_underwater;
		}
		else if (weapon_definition &&
			weapon_definition->weapon.ai_minimum_target_range > 0.0f &&
			actor->control.current_fire_target_range < weapon_definition->weapon.ai_minimum_target_range)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_minimum_range;
		}
		else if ((!actor->orders.combat.use_manual_target_point && (!aiming_at_target(actor_index) || !looking_at_target(actor_index))) ||
			actor->control.aiming_away_from_primary)
		{
			fire_at_target = false;
			firing_decision = _firing_decision_wrong_target;
		}
		else if (actor->control.fire_state == _actor_fire_state_bursting)
		{
			fire_at_target = true;
		}
		else
		{
			actor->control.current_fire_target_visible =
				actor->control.current_fire_target_line_of_sight == _ai_line_of_sight_clear ||
				actor->control.current_fire_target_line_of_sight == _ai_line_of_sight_occluded;

			if (!actor->orders.combat.disregard_visibility &&
				!actor->control.current_fire_target_visible &&
				!actor->control.current_fire_target_bombardment)
			{
				fire_at_target = false;
				firing_decision = _firing_decision_not_visible;
			}
			else if (!actor->orders.combat.override_firing_restrictions &&
				actor->control.current_fire_target_range >= actor->control.weapon_maximum_range)
			{
				fire_at_target = false;
				firing_decision = _firing_decision_outside_range;
			}
			else
			{
				fire_at_target = true;
				actor->control.aiming_at_fire_target = true;
				debug_info->fire_alignment_time = game_time_get();

				{
					real_vector3d weapon_vector;
					real alignment_threshold;
					real alignment;

					if (actor->control.current_fire_target_range < 1.5f)
					{
						alignment_threshold = (0.97f - k_sqrt2 / 2.0f) * actor->control.current_fire_target_range / 1.5f + k_sqrt2 / 2.0f;
					}
					else
					{
						alignment_threshold = 0.97f;
					}

					actor_get_weapon_vector(actor_index, &weapon_vector);
					alignment = dot_product3d(&actor->control.current_fire_target_aim_vector, &weapon_vector);

					if (alignment < alignment_threshold)
					{
						hold_burst_start = true;
					}

					debug_info->fire_alignment_weapon_vector = weapon_vector;
					debug_info->fire_alignment_aim_vector = actor->control.current_fire_target_aim_vector;
					debug_info->fire_alignment_threshold = alignment_threshold;
					debug_info->fire_alignment_dot_product = alignment;
					debug_info->fire_alignment_aligned = alignment >= alignment_threshold;
					debug_info->fire_alignment_ignored = false;
				}
			}
		}
	}

	if (!fire_at_target)
	{
		actor->control.fire_state = _actor_fire_state_none;
	}

	if (actor->control.fire_state != _actor_fire_state_none)
	{
		match_assert(THIS_FILE, 573, firing_decision == NONE);

		switch (actor->control.fire_state)
		{
			case _actor_fire_state_wild:
			firing_decision = _firing_decision_firing_wildly;
			break;

			case _actor_fire_state_holding:
			firing_decision = actor->control.fire_state_timer ? _firing_decision_first_burst_delay : _firing_decision_first_burst_align;
			break;

			case _actor_fire_state_bursting:
			firing_decision = _firing_decision_bursting;
			break;

			case _actor_fire_state_pausing:
			firing_decision = actor->control.fire_state_timer ? _firing_decision_burst_pause : _firing_decision_burst_pause_align;
			break;

			default:
			match_vassert(THIS_FILE, 594, false, NULL);
			break;
		}
	}

	switch (actor->control.fire_state)
	{
		case _actor_fire_state_none:
		if (fire_at_target)
		{
			new_state = _actor_fire_state_holding;
		}
		break;

		case _actor_fire_state_holding:
		if (!hold_burst_start && actor->control.fire_state_timer == 0)
		{
			new_state = _actor_fire_state_bursting;
		}
		break;

		case _actor_fire_state_bursting:
		if (actor->control.fire_state_timer == 0)
		{
			new_state = _actor_fire_state_pausing;
		}
		break;

		case _actor_fire_state_pausing:
		if (!hold_burst_start && actor->control.fire_state_timer == 0)
		{
			new_state = _actor_fire_state_bursting;
		}
		break;

		case _actor_fire_state_wild:
		if (actor->control.fire_state_timer == 0)
		{
			new_state = _actor_fire_state_none;
		}
		break;

		default:
		match_vassert(THIS_FILE, 638, false, NULL);
		break;
	}

	if (new_state != NONE)
	{
		match_assert(THIS_FILE, 644, new_state!=actor->control.fire_state);

		switch (new_state)
		{
			case _actor_fire_state_holding:
		{
			bool delayed = actor_start_first_burst_delay(actor_index, weapon_properties);

			if (!delayed && !hold_burst_start)
			{
				new_state = _actor_fire_state_bursting;
				actor_start_burst(actor_index);
			}
			break;
		}

			case _actor_fire_state_bursting:
			match_assert(THIS_FILE, 667, !hold_burst_start);
			actor_start_burst(actor_index);
			break;

			case _actor_fire_state_pausing:
			actor_start_pause(actor_index);
			break;
		}

		actor->control.fire_state = new_state;
	}

	if (weapon_properties)
	{
		bool fire_primary = false;
		bool fire_secondary = false;

		actor->control.burst_aim_by_vector = false;

		if (actor->control.fire_state == _actor_fire_state_wild)
		{
			fire_primary = true;
		}
		else if (actor->control.fire_state == _actor_fire_state_bursting)
		{
			long ignore_unit_index = NONE;
			long blocking_prop_index;
			real_point3d gun_position;
			real_vector3d fire_vector;

			match_assert(THIS_FILE, 697, weapon_index != NONE);

			actor->control.burst_origin = actor->control.burst_initial_position;
			debug_info->burst_tracked_position = actor->control.burst_origin;
			debug_info->burst_lead_vector = *global_zero_vector3d;

			if (actor->control.current_fire_target_type == _actor_fire_target_prop)
			{
				prop_ref_datum *prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);
				prop_state *state = prop_state_get(prop_ref);
				real track_fraction;
				real_vector3d target_motion;
				real lead_fraction;

				debug_info->burst_last_known_position = state->center_of_mass;
				ignore_unit_index = state->parent_object_index;

				track_fraction = weapon_properties->target_track_fraction;
				track_fraction += game_difficulty_get_team_value(_game_difficulty_target_tracking_bonus, actor->meta.team_index);
				track_fraction = MIN(1.0f, track_fraction);

				if (track_fraction > 0.0f && !actor->control.current_fire_target_bombardment)
				{
					vector_from_points3d(&actor->control.burst_initial_position, &state->center_of_mass, &target_motion);
					point_from_line3d(&actor->control.burst_origin, &target_motion, weapon_properties->target_track_fraction, &actor->control.burst_origin);
				}

				debug_info->burst_tracked_position = actor->control.burst_origin;

				lead_fraction = weapon_properties->target_lead_fraction;
				lead_fraction += game_difficulty_get_team_value(_game_difficulty_target_leading_bonus, actor->meta.team_index);
				lead_fraction = MIN(1.0f, lead_fraction);

				if (lead_fraction > 0.0f)
				{
					real time_to_target = weapon_estimate_time_to_target(weapon_index, actor->control.fire_burst_secondary ? 1 : 0, actor->control.current_fire_target_distance);
					real_vector3d lead_vector;

					scale_vector3d(&state->velocity, time_to_target, &lead_vector);
					debug_info->burst_lead_vector = lead_vector;
					point_from_line3d(&actor->control.burst_origin, &lead_vector, weapon_properties->target_lead_fraction, &actor->control.burst_origin);
				}
			}
			else
			{
				match_assert(THIS_FILE, 763, actor->control.current_fire_target_type == _actor_fire_target_manual_point);
				debug_info->burst_last_known_position = actor->control.burst_origin;
			}

			add_vectors3d(&actor->control.burst_adjustment, &actor->control.burst_relative_position, &actor->control.burst_relative_position);
			point_from_line3d(&actor->control.burst_origin, &actor->control.burst_relative_position, 1.0f, &actor->control.burst_target);

			if (actor->input.vehicle_index != NONE)
			{
				unit_get_camera_position(actor->meta.unit_index, &gun_position);
			}
			else
			{
				real_vector3d *gun_offset = NULL;

				if (actor->control.crouching)
				{
					if (magnitude_squared3d(&weapon_properties->gun_offset_crouch) > ACTOR_COMBAT_GUN_OFFSET_EPSILON)
					{
						gun_offset = &weapon_properties->gun_offset_crouch;
					}
				}
				else
				{
					if (magnitude_squared3d(&weapon_properties->gun_offset_stand) > ACTOR_COMBAT_GUN_OFFSET_EPSILON)
					{
						gun_offset = &weapon_properties->gun_offset_stand;
					}
				}

				if (!gun_offset)
				{
					gun_position = actor->input.position.head_position;
				}
				else
				{
					real_vector3d horizontal_aiming_vector;

					vector_from_points3d(&actor->control.burst_target, &actor->input.position.body_position, &horizontal_aiming_vector);

					if (normalize2d((real_vector2d *)&horizontal_aiming_vector) > 0.0f)
					{
						horizontal_aiming_vector.k = 0.0f;
					}
					else
					{
						horizontal_aiming_vector = actor->input.facing_vector;
					}

					unit_estimate_position(
						actor->meta.unit_index,
						_unit_estimate_gun_position,
						&actor->input.position.body_position,
						&horizontal_aiming_vector,
						gun_offset,
						&gun_position);
				}
			}

			{
				bool aiming_success;
				bool aim_linear;

				aiming_success = weapon_aim(
					weapon_index,
					actor->control.fire_burst_secondary ? 1 : 0,
					&gun_position,
					&actor->control.burst_target,
					actor->control.current_fire_target_superballistic,
					&actor->control.burst_aim_vector,
					NULL,
					NULL,
					&aim_linear);
				match_assert(THIS_FILE, 846, aiming_success);
				match_assert_valid_real_normal3d(THIS_FILE, 847, &actor->control.burst_aim_vector);

				actor->control.burst_aim_by_vector = !aim_linear;
				vector_from_points3d(&gun_position, &actor->control.burst_target, &fire_vector);

				if (ai_test_line_of_fire(actor_index, ignore_unit_index, &gun_position, &fire_vector, &blocking_prop_index))
				{
					actor->control.blocked_communication_timer = 0;

					if (actor->control.fire_burst_secondary)
					{
						fire_secondary = true;
					}
					else
					{
						fire_primary = true;
					}
				}
				else
				{
					actor->control.blocked_communication_timer++;
					actor->control.fire_state_timer++;
					firing_decision = _firing_decision_blocked;

					if (actor->control.blocked_communication_timer >= ACTOR_COMBAT_BLOCKED_COMMUNICATION_TICKS &&
						target_get_prop_class(actor) >= _prop_class_visible_enemy)
					{
						long blocking_unit_index = NONE;

						if (blocking_prop_index != NONE)
						{
							prop_ref_datum *prop_ref = prop_ref_get(blocking_prop_index);

							blocking_unit_index = prop_ref->object_index;
						}

						ai_communication_event(_ai_communication_blocked, actor->meta.unit_index, blocking_unit_index, _comm_hostility_friend, NONE, NULL);
						actor->control.blocked_communication_timer = 0;
					}
				}
			}
		}

		{
			bool primary_trigger = false;
			bool secondary_trigger = false;
			real analog_primary_trigger = 0.0f;

			if (fire_primary)
			{
				real rate_of_fire = weapon_properties->rate_of_fire;

				if (actor->control.overcharging_weapon)
				{
					actor->control.overcharging_weapon = false;
				}
				else if (rate_of_fire == 0.0f)
				{
					primary_trigger = true;
					analog_primary_trigger = 1.0f;
				}
				else if (actor->control.trigger_delay_timer == 0)
				{
					actor_burst_geometry *burst_geometry;
					actor_firing_pattern *firing_pattern = NULL;
					short trigger_delay;

					primary_trigger = true;
					analog_primary_trigger = 1.0f;
					rate_of_fire *= game_difficulty_get_team_value(_game_difficulty_rate_of_fire_scale, actor->meta.team_index);
					actor_combat_get_firing_parameters(actor_index, weapon_properties, &burst_geometry, &firing_pattern);

					if (firing_pattern && firing_pattern->rate_of_fire_modifier > 0.0f)
					{
						rate_of_fire *= firing_pattern->rate_of_fire_modifier;
					}

					debug_info->shooting_rof = rate_of_fire;
					trigger_delay = (short)real_to_long_round(TICKS_PER_SECOND / rate_of_fire);
					actor->control.trigger_delay_timer = MAX(ACTOR_COMBAT_MINIMUM_TRIGGER_DELAY_TICKS, trigger_delay);
				}
			}
			else if (fire_secondary)
			{
				if (actor->control.overcharging_weapon)
				{
					actor->control.overcharging_weapon = false;
				}
				else
				{
					secondary_trigger = true;
				}
			}
			else if (actor->control.overcharging_weapon)
			{
				primary_trigger = true;
				analog_primary_trigger = 1.0f;
			}

			actor_unit_control_primary_trigger(actor_index, primary_trigger, analog_primary_trigger);
			actor_unit_control_secondary_trigger(actor_index, secondary_trigger);
		}
	}

	debug_info->firing_decision = firing_decision;
}

static bool actor_combat_enable_special_fire_situation(long actor_index, short special_fire_situation)
{
	actor_datum *actor = actor_get(actor_index);
	bool result = false;

	switch (special_fire_situation)
	{
		case _actor_special_fire_situation_enemy_visible:
		result = actor->control.current_fire_target_type == _actor_fire_target_prop &&
			target_get_prop_class(actor) >= _prop_class_visible_enemy;
		break;

		case _actor_special_fire_situation_enemy_out_of_sight:
		result = actor->control.current_fire_target_type == _actor_fire_target_none &&
			target_get_prop_class(actor) >= _prop_class_uninspected_orphan &&
			actor->target.target_really_alive &&
			actor->target.since_any_target_visible_timer >= ACTOR_COMBAT_OUT_OF_SIGHT_TICKS;
		break;

		case _actor_special_fire_situation_strafing:
		result = actor->control.current_fire_target_type == _actor_fire_target_prop &&
			target_get_prop_class(actor) >= _prop_class_visible_enemy &&
			actor->input.vehicle_gunner;
		break;
	}

	return result;
}

static bool actor_combat_allow_special_fire_situation(long actor_index, short special_fire_situation)
{
	actor_datum *actor = actor_get(actor_index);
	bool result = true;

	switch (special_fire_situation)
	{
		case _actor_special_fire_situation_strafing:
	{
		prop_ref_datum *prop_ref;
		prop_state *state;

		match_assert(THIS_FILE, 1029, actor->control.current_fire_target_type == _actor_fire_target_prop);

		prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);
		state = prop_state_get(prop_ref);

		if (state->vehicle_index != NONE)
		{
			result = true;
		}
		else if (prop_get(prop_ref->prop_index)->player)
		{
			result = false;
		}
		else
		{
			short enemies_nearby = 0;

			actor_combat_check_collateral_damage(actor_index, ACTOR_COMBAT_STRAFING_ENEMY_RADIUS, 0.0f, &state->body_position, &enemies_nearby);
			result = enemies_nearby >= ACTOR_COMBAT_STRAFING_MINIMUM_ENEMY_COUNT;
		}
		break;
	}
	}

	return result;
}

void actor_combat_fire_wildly(long actor_index, long fire_ticks)
{
	actor_datum *actor = actor_get(actor_index);

	actor->control.fire_state = _actor_fire_state_wild;
	actor->control.fire_state_timer = (short)fire_ticks;
}

void actor_combat_disable_bursts(long actor_index, long disable_timer)
{
	actor_datum *actor = actor_get(actor_index);

	actor->control.burst_disable_timer = (short)MAX(actor->control.burst_disable_timer, disable_timer);
}

bool actor_firing_blindly(long actor_index)
{
	actor_datum *actor = actor_get(actor_index);

	return actor->control.fire_state == _actor_fire_state_wild;
}

bool actor_combat_currently_firing_burst(long actor_index)
{
	actor_datum *actor = actor_get(actor_index);
	bool result = false;

	if (actor->control.current_fire_target_type > _actor_fire_target_none)
	{
		result = actor->control.fire_state == _actor_fire_state_bursting;
	}

	return result;
}

long actor_aim_projectile(long actor_index, real_point3d const *origin, real_vector3d *vector, real *error_reference)
{
	actor_datum *actor = actor_get(actor_index);
	long target_unit_index = NONE;

	if (actor->control.fire_state == _actor_fire_state_bursting)
	{
		actor_debug_info *debug_info = &actor_debug_array[DATUM_INDEX_TO_ABSOLUTE_INDEX(actor_index)];

		debug_info->aim_last_time = game_time_get();

		if (actor->control.current_fire_target_type == _actor_fire_target_prop && actor->control.current_fire_target_prop_index != NONE)
		{
			prop_ref_datum *prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);

			if (prop_acknowledged(prop_ref))
			{
				target_unit_index = prop_ref->object_index;
			}
		}

		match_assert(THIS_FILE, 1133, vector);

		debug_info->aim_last_by_vector = actor->control.burst_aim_by_vector;
		debug_info->aim_last_origin = *origin;

		if (actor->control.burst_aim_by_vector)
		{
			*vector = actor->control.burst_aim_vector;
		}
		else
		{
			debug_info->aim_last_target = actor->control.burst_target;
			vector_from_points3d(origin, &actor->control.burst_target, vector);
			normalize3d(vector);
		}

		match_assert_valid_real_normal3d(THIS_FILE, 1152, vector);

		debug_info->aim_last_vector = *vector;

		{
			real_vector3d weapon_vector;

			actor_get_weapon_vector(actor_index, &weapon_vector);

			if (dot_product3d(vector, &weapon_vector) < k_cosine30)
			{
				real_vector3d rotation_axis;
				bool rotate = true;

				cross_product3d(&weapon_vector, vector, &rotation_axis);

				if (normalize3d(&rotation_axis) == 0.0f)
				{
					perpendicular3d(&weapon_vector, &rotation_axis);

					if (normalize3d(&rotation_axis) == 0.0f)
					{
						rotate = false;
					}
				}

				*vector = weapon_vector;

				if (rotate)
				{
					rotate_vector_about_axis(vector, &rotation_axis, k_sine30, k_cosine30);
				}

				debug_info->aim_last_rotated = true;
				debug_info->aim_last_rotated_original_vector = weapon_vector;
				debug_info->aim_last_rotated_vector = *vector;
			}
			else
			{
				debug_info->aim_last_rotated = false;
			}
		}

		*error_reference = actor->control.burst_error;
	}

	return target_unit_index;
}

weapon_definition *actor_get_weapon_definition(long actor_index)
{
	weapon_definition *weapon_definition = NULL;
	long weapon_index = actor_get_weapon(actor_index);

	if (weapon_index != NONE)
	{
		weapon_datum *weapon = weapon_get(weapon_index);

		weapon_definition = weapon_definition_get(weapon->definition_index);
	}

	return weapon_definition;
}

static void actor_get_weapon_vector(long actor_index, real_vector3d *weapon_vector)
{
	actor_datum *actor = actor_get(actor_index);
	long unit_index = actor->meta.unit_index;
	bool done = false;

	match_assert(THIS_FILE, 1228, weapon_vector);

	if (actor->input.vehicle_gunner)
	{
		vehicle_datum *vehicle = vehicle_get(actor->input.vehicle_index);
		vehicle_definition *vehicle_definition = vehicle_definition_get(vehicle->definition_index);

		unit_index = actor->input.vehicle_index;

		if (TEST_FLAG(vehicle_definition->vehicle.flags, _vehicle_ai_weapon_cannot_rotate_bit))
		{
			*weapon_vector = vehicle->object.forward;
			done = true;
		}
	}

	if (!done)
	{
		unit_get_aiming_vector(unit_index, weapon_vector);
		unit_clip_to_aiming_bounds(unit_index, weapon_vector, true);
	}
}

static void actor_combat_find_nearby_target(real_point3d *target_point, real miss_distance)
{
	real_vector3d offset_vector;
	real_point3d cast_from_point;
	real_point3d new_target;
	collision_result collision;

	point_from_line3d(target_point, global_up3d, 1.5f, &cast_from_point);
	vector3d_from_angle(&offset_vector, _real_random_range(get_global_random_seed_address(), THIS_FILE, 1285, -_pi, _pi));
	point_from_line3d(&cast_from_point, &offset_vector, miss_distance, &new_target);

	if (collision_test_line(
		FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_back_facing_surfaces_bit) | FLAG(_collision_test_structure_bit),
		target_point,
		&cast_from_point,
		NONE,
		&collision))
	{
		cast_from_point = *target_point;
	}

	if (collision_test_line(
		FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_back_facing_surfaces_bit) | FLAG(_collision_test_structure_bit),
		&cast_from_point,
		&new_target,
		NONE,
		&collision))
	{
		real distance = collision.t * miss_distance - 0.1f;

		distance = MAX(0.0f, distance);
		point_from_line3d(&cast_from_point, &offset_vector, distance, &new_target);
	}

	*target_point = new_target;
}

static void actor_start_burst(long actor_index)
{
	actor_datum *actor = actor_get(actor_index);
	character_weapon_properties *weapon_properties = actor_weapon_properties_get(actor_index);
	actor_burst_geometry *geometry = NULL;
	actor_firing_pattern *pattern = NULL;
	bool bombardment = false;
	vehicle_datum *vehicle;
	real burst_duration;
	real error;

	if (actor->control.next_burst_secondary &&
		!actor_combat_allow_special_fire_situation(actor_index, weapon_properties->special_fire_situation))
	{
		actor->control.next_burst_secondary = false;
	}

	actor->control.fire_burst_secondary = actor->control.next_burst_secondary;
	actor->control.next_burst_secondary = false;

	if (actor->input.vehicle_index == NONE)
	{
		actor->control.firing_while_moving = actor->input.in_midair || actor->control.moving;
	}
	else
	{
		vehicle = vehicle_get(actor->input.vehicle_index);
		actor->control.firing_while_moving = magnitude_squared3d(&vehicle->object.translational_velocity) > 1.0f;
	}

	actor->control.firing_at_new_target = false;
	actor_combat_get_firing_parameters(actor_index, weapon_properties, &geometry, &pattern);

	if (actor->orders.combat.override_burst_duration > 0.0f)
	{
		burst_duration = actor->orders.combat.override_burst_duration;
	}
	else
	{
		burst_duration = _real_random_range(get_global_random_seed_address(), THIS_FILE, 1378, geometry->burst_duration_lower_bound, geometry->burst_duration_upper_bound);

		if (pattern && pattern->burst_duration_modifier != 0.0f)
		{
			burst_duration *= pattern->burst_duration_modifier;
		}
	}

	actor->control.fire_state_timer = (short)(burst_duration * TICKS_PER_SECOND);

	error = weapon_properties->projectile_error_angle;
	error *= game_difficulty_get_team_value(_game_difficulty_fire_projectile_error_scale, actor->meta.team_index);

	if (pattern && pattern->error_angle_modifier != 0.0f)
	{
		error *= pattern->error_angle_modifier;
	}

	actor->control.burst_error = error;
	actor->control.burst_damage_modifier = 0.0f;

	if (weapon_properties->weapon_damage_modifier > 0.0f)
	{
		actor->control.burst_damage_modifier = weapon_properties->weapon_damage_modifier;
	}

	if (actor->control.fire_burst_secondary || actor->control.overcharging_weapon)
	{
		if (weapon_properties->special_damage_modifier > 0.0f)
		{
			actor->control.burst_damage_modifier *= weapon_properties->special_damage_modifier;
		}

		actor->control.burst_error += weapon_properties->special_projectile_error;
	}

	if (weapon_properties->weapon_bombardment_range > 0.0f &&
		actor->control.current_fire_target_type == _actor_fire_target_prop)
	{
		prop_ref_datum *prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);

		bombardment = !(prop_acknowledged(prop_ref) && prop_ref->perception != 0);
	}

	{
		real_point3d origin;
		real_vector3d offset;
		real_vector3d adjustment;
		real_vector3d x;
		real_vector3d y;
		real_vector3d z;
		real origin_angle;
		real return_angle;
		real origin_radius;
		real return_length;
		real origin_cosine;
		real origin_sine;
		real return_cosine;
		real return_sine;

		origin = actor->control.current_fire_target_position;

		if (bombardment)
		{
			actor_combat_find_nearby_target(&origin, weapon_properties->weapon_bombardment_range);
		}

		vector_from_points3d(&actor->input.position.head_position, &origin, &z);
		set_real_vector3d(&y, 0.0f, 0.0f, 1.0f);
		cross_product3d(&z, &y, &x);
		normalize3d(&x);

		if (random_bool())
		{
			negate_vector3d(&x, &x);
		}

		origin_angle = _real_random_range(get_global_random_seed_address(), THIS_FILE, 1526, -geometry->burst_origin_angle, geometry->burst_origin_angle);
		return_angle = _real_random_range(get_global_random_seed_address(), THIS_FILE, 1529, -geometry->burst_return_angle, geometry->burst_return_angle) + origin_angle;
		origin_radius = game_difficulty_get_team_value(_game_difficulty_burst_error_scale, actor->meta.team_index) * geometry->burst_origin_radius;
		return_length = _real_random_range(get_global_random_seed_address(), THIS_FILE, 1535, geometry->burst_return_length_lower_bound, geometry->burst_return_length_upper_bound);
		return_length *= game_difficulty_get_team_value(_game_difficulty_burst_error_scale, actor->meta.team_index);

		if (actor->control.fire_state_timer > 0 && geometry->burst_maximum_angular_velocity > 0.0f)
		{
			real maximum_angle = (real)actor->control.fire_state_timer * geometry->burst_maximum_angular_velocity / TICKS_PER_SECOND;
			real maximum_radius;

			maximum_angle = MIN(maximum_angle, _pi / 4.0f);
			maximum_radius = tangent(maximum_angle) * actor->control.current_fire_target_range;

			if (origin_radius > maximum_radius)
			{
				real scale;

				if (origin_radius < maximum_radius * 1.5f)
				{
					scale = origin_radius / maximum_radius;
					actor->control.fire_state_timer = (short)real_to_long_round((real)actor->control.fire_state_timer * scale);
				}
				else
				{
					scale = 1.5f;
					actor->control.fire_state_timer = (short)real_to_long_round((real)actor->control.fire_state_timer * scale);
					maximum_radius *= scale;
					return_length *= maximum_radius / origin_radius;
					origin_radius = maximum_radius;
				}
			}
		}

		origin_cosine = cosine(origin_angle);
		origin_sine = sine(origin_angle);
		return_cosine = cosine(return_angle);
		return_sine = sine(return_angle);

		offset.i = (x.i * origin_cosine + y.i * origin_sine) * origin_radius;
		offset.j = (x.j * origin_cosine + y.j * origin_sine) * origin_radius;
		offset.k = (x.k * origin_cosine + y.k * origin_sine) * origin_radius;

		adjustment.i = -return_length * (x.i * return_cosine + y.i * return_sine);
		adjustment.j = -return_length * (x.j * return_cosine + y.j * return_sine);
		adjustment.k = -return_length * (x.k * return_cosine + y.k * return_sine);

		if (actor->control.fire_state_timer > 0)
		{
			scale_vector3d(&adjustment, 1.0f / (real)actor->control.fire_state_timer, &adjustment);
		}

		actor->control.burst_initial_position = origin;
		actor->control.burst_relative_position = offset;
		actor->control.burst_adjustment = adjustment;
		point_from_line3d(&actor->control.burst_initial_position, &actor->control.burst_relative_position, 1.0f, &actor->control.burst_target);
	}

	if (actor->state.combat_status >= _actor_combat_status_visible)
	{
		short communication_type;
		bool ally = false;
		long target_unit_index = NONE;

		if (actor->control.current_fire_target_type == _actor_fire_target_prop)
		{
			prop_ref_datum *prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);

			ally = prop_get(prop_ref->prop_index)->ally;
			target_unit_index = prop_ref->object_index;
		}

		if (actor->emotions.berserk)
		{
			communication_type = _ai_communication_shooting_berserk;
		}
		else if (ally)
		{
			communication_type = _ai_communication_shooting_traitor;
		}
		else if (actor->situation.visible_enemies >= 5)
		{
			communication_type = _ai_communication_shooting_group;
		}
		else if (actor->input.vehicle_gunner)
		{
			communication_type = _ai_communication_shooting_vehicle;
		}
		else
		{
			communication_type = _ai_communication_shooting;
		}

		ai_communication_event(communication_type, actor->meta.unit_index, target_unit_index, _comm_hostility_enemy, NONE, NULL);
	}
}

static void actor_start_pause(long actor_index)
{
	actor_datum *actor = actor_get(actor_index);
	actor_burst_geometry *geometry = NULL;
	actor_firing_pattern *pattern = NULL;
	character_weapon_properties *weapon_properties = actor_weapon_properties_get(actor_index);
	real pause_time;

	actor_combat_get_firing_parameters(actor_index, weapon_properties, &geometry, &pattern);

	pause_time = _real_random_range(get_global_random_seed_address(), THIS_FILE, 1668, geometry->burst_separation_lower_bound, geometry->burst_separation_upper_bound);
	pause_time *= game_difficulty_get_team_value(_game_difficulty_burst_separation_delay_scale, actor->meta.team_index);

	if (pattern && pattern->burst_separation_modifier != 0.0f)
	{
		pause_time *= pattern->burst_separation_modifier;
	}

	actor->control.fire_state_timer = (short)(pause_time * TICKS_PER_SECOND);
}

static bool actor_start_first_burst_delay(long actor_index, character_weapon_properties *weapon_properties)
{
	actor_datum *actor = actor_get(actor_index);
	bool fire_immediately = actor->orders.combat.override_firing_restrictions;

	if (actor->control.current_fire_target_type == _actor_fire_target_prop)
	{
		prop_ref_datum *prop_ref = prop_ref_get(actor->control.current_fire_target_prop_index);

		if (prop_ref->status >= _prop_status_orphan)
		{
			fire_immediately = true;
		}
	}

	if (fire_immediately || !weapon_properties)
	{
		actor->control.fire_state_timer = 0;
	}
	else if (weapon_properties)
	{
		real delay = _real_random_range(get_global_random_seed_address(), THIS_FILE, 1717, weapon_properties->first_burst_delay_lower_bound, weapon_properties->first_burst_delay_upper_bound);

		actor->control.fire_state_timer = (short)(delay * TICKS_PER_SECOND);
	}

	return !fire_immediately;
}

static void actor_combat_get_firing_parameters(long actor_index, character_weapon_properties *weapon_properties, actor_burst_geometry **burst_geometry_reference, actor_firing_pattern **firing_pattern_reference)
{
	actor_burst_geometry *burst_geometry = &weapon_properties->burst_geometry;

	match_assert(THIS_FILE, 1752, burst_geometry_reference && firing_pattern_reference);

	*burst_geometry_reference = burst_geometry;
	*firing_pattern_reference = NULL;
}

static projectile_definition *actor_get_grenade_definition(short grenade_type)
{
	s_game_globals_grenade *grenade = scenario_get_game_globals()->grenades.count ? TAG_BLOCK_GET_ELEMENT(&scenario_get_game_globals()->grenades, grenade_type, s_game_globals_grenade) : NULL;
	projectile_definition *projectile_definition = NULL;

	if (grenade && grenade->projectile.index != NONE)
	{
		projectile_definition = projectile_definition_get(grenade->projectile.index);
	}

	return projectile_definition;
}

static bool actor_combat_retarget_grenade(long actor_index, real_point3d const *desired_grenade_target)
{
	actor_datum *actor = actor_get(actor_index);
	character_grenade_properties *grenade_properties = actor_grenade_properties_get(actor_index);
	bool result = false;

	if (grenade_properties && actor_combat_check_collateral_damage(
		actor_index,
		grenade_properties->enemy_radius,
		grenade_properties->collateral_damage_radius,
		desired_grenade_target,
		NULL))
	{
		actor->control.grenade_current_target = *desired_grenade_target;
		result = true;
	}

	return result;
}

static bool actor_combat_reaim_grenade(long actor_index, real_point3d const *grenade_origin)
{
	actor_datum *actor = actor_get(actor_index);
	character_grenade_properties *grenade_properties = actor_grenade_properties_get(actor_index);
	projectile_definition *projectile_definition;
	real_vector3d aim_vector;
	real aim_speed;
	real arc_time;
	bool linear;
	bool result = false;

	if (!grenade_properties)
	{
		return false;
	}

	projectile_definition = actor_get_grenade_definition(grenade_properties->grenade_type);

	match_assert(THIS_FILE, 1819, projectile_definition);

	if (projectile_aim(
		projectile_definition,
		grenade_origin,
		&actor->control.grenade_current_target,
		NULL,
		NULL,
		NULL,
		&actor->control.grenade_current_aim_speed,
		actor->control.grenade_current_lob,
		&aim_vector,
		&aim_speed,
		&arc_time,
		NULL,
		&linear))
	{
		real_vector2d horizontal_aiming_direction;

		horizontal_aiming_direction.i = aim_vector.i;
		horizontal_aiming_direction.j = aim_vector.j;

		if (normalize2d(&horizontal_aiming_direction) > 0.0f &&
			dot_product2d(&horizontal_aiming_direction, (real_vector2d *)&actor->input.facing_vector) > k_cosine30)
		{
			real_vector3d arc_initial_velocity;
			real arc_acceleration;

			scale_vector3d(&aim_vector, aim_speed, &arc_initial_velocity);
			arc_acceleration = linear ? 0.0f : projectile_get_ballistic_acceleration(projectile_definition);

			if (ai_test_ballistic_line_of_fire(
				actor_index,
				grenade_origin,
				arc_time,
				&arc_initial_velocity,
				arc_acceleration,
				actor->control.grenade_current_ignore_object_index,
				actor->input.vehicle_index != NONE))
			{
				actor->control.grenade_current_aim_vector = aim_vector;
				actor->control.grenade_current_aim_speed = aim_speed;
				result = true;
			}
		}
	}

	return result;
}

static bool actor_combat_build_grenade_trajectory(short grenade_type, real_point3d const *grenade_origin, real velocity_max, real_point3d const *desired_impact_point, real *optional_ballistic_fraction_min, bool lob, real_vector3d *aim_vector, real *aim_speed, real *arc_time, real_vector3d *arc_initial_velocity, real *arc_acceleration)
{
	bool result = false;
	projectile_definition *projectile_definition;

	match_assert(THIS_FILE, 1869, grenade_origin && desired_impact_point && aim_vector && aim_speed);

	projectile_definition = actor_get_grenade_definition(grenade_type);

	if (projectile_definition)
	{
		bool linear = false;

		if (projectile_aim(
			projectile_definition,
			grenade_origin,
			desired_impact_point,
			&velocity_max,
			NULL,
			optional_ballistic_fraction_min,
			NULL,
			false,
			aim_vector,
			aim_speed,
			arc_time,
			NULL,
			&linear))
		{
			result = true;

			if (arc_initial_velocity)
			{
				scale_vector3d(aim_vector, *aim_speed, arc_initial_velocity);
			}

			if (arc_acceleration)
			{
				*arc_acceleration = linear ? 0.0f : projectile_get_ballistic_acceleration(projectile_definition);
			}
		}
	}

	return result;
}

long actor_aim_grenade(long actor_index, real_point3d const *origin, real_vector3d *vector)
{
	actor_datum *actor = actor_get(actor_index);
	long target_unit_index = NONE;
	real_vector3d aim_vector;

	if (actor->control.grenade_current_prop_index != NONE)
	{
		prop_ref_datum *prop_ref = prop_ref_get(actor->control.grenade_current_prop_index);

		if (prop_acknowledged(prop_ref))
		{
			target_unit_index = prop_ref->object_index;
		}

		if (prop_ref->status > _prop_status_unacknowledged)
		{
			prop_state *state = prop_state_get(prop_ref);
			real_point3d new_desired_target = state->body_position;

			new_desired_target.z += ACTOR_COMBAT_GRENADE_TARGET_HEIGHT;
			actor_combat_retarget_grenade(actor_index, &new_desired_target);
		}
	}

	actor_combat_reaim_grenade(actor_index, origin);
	aim_vector = actor->control.grenade_current_aim_vector;

	if (actor->input.vehicle_index == NONE)
	{
		real_vector2d horizontal_aim_vector = *(real_vector2d *)&aim_vector;
		real horizontal_magnitude = normalize2d(&horizontal_aim_vector);

		if (horizontal_magnitude > 0.0f &&
			dot_product2d((real_vector2d *)&actor->input.facing_vector, &horizontal_aim_vector) < 0.0f)
		{
			real_vector3d new_aim_vector = actor->input.facing_vector;
			bool rotate_left = cross_product2d((real_vector2d *)&actor->input.facing_vector, &horizontal_aim_vector) > 0.0f;

			rotate_vector_about_axis(&new_aim_vector, global_up3d, (rotate_left ? 1 : -1) * k_sine30, 0.0f);

			if (normalize2d((real_vector2d *)&new_aim_vector) > 0.0f)
			{
				new_aim_vector.i *= horizontal_magnitude;
				new_aim_vector.j *= horizontal_magnitude;
			}
			else
			{
				new_aim_vector.i = aim_vector.i;
				new_aim_vector.j = aim_vector.j;
			}

			new_aim_vector.k = aim_vector.k;
			match_assert_valid_real_normal3d(THIS_FILE, 1966, &new_aim_vector);

			aim_vector = new_aim_vector;
		}
	}

	scale_vector3d(&aim_vector, actor->control.grenade_current_aim_speed, vector);
	match_assert_valid_real_vector3d(THIS_FILE, 1975, &aim_vector);

	return target_unit_index;
}

bool actor_combat_find_grenade_target(long actor_index, real_point3d const *grenade_target, long grenade_target_prop_index, long *grenade_ignore_object_index)
{
	actor_datum *actor = actor_get(actor_index);
	character_grenade_properties *grenade_properties = actor_grenade_properties_get(actor_index);
	bool result = false;

	if (!grenade_properties)
	{
		return false;
	}

	real distance = distance3d(&actor->input.position.body_position, grenade_target);

	if (distance > grenade_properties->grenade_range_lower_bound &&
		distance < grenade_properties->grenade_range_upper_bound)
	{
		if (grenade_target_prop_index != NONE)
		{
			prop_ref_datum *prop_ref = prop_ref_get(grenade_target_prop_index);
			prop_state *state = prop_state_get(prop_ref);

			if (prop_get(prop_ref->prop_index)->enemy &&
				!state->dead &&
				((prop_ref->status >= _prop_status_acknowledged && prop_ref->status <= _prop_status_becoming_orphaned) || uninspected_orphan(prop_ref)))
			{
				*grenade_ignore_object_index = state->vehicle_index;
				result = true;
			}
		}
		else
		{
			result = true;
		}
	}

	return result;
}

bool actor_combat_check_collateral_damage(long actor_index, real enemy_radius, real collateral_damage_radius, real_point3d const *target_point, short *enemy_count_reference)
{
	actor_datum *actor = actor_get(actor_index);
	bool result = true;
	short enemy_count = 0;
	long enemy_actor_indices[MAXIMUM_COLLATERAL_DAMAGE_ENEMY_ACTORS];
	short enemy_actor_count = 0;

	{
		actor_prop_ref_iterator iterator;
		prop_ref_datum *prop_ref;

		actor_prop_ref_iterator_new(&iterator, actor_index);

		while ((prop_ref = actor_prop_ref_iterator_next(&iterator)) != NULL)
		{
			prop_state *state = prop_state_get(prop_ref);

			if (prop_acknowledged(prop_ref) && !state->dead)
			{
				if (prop_get(prop_ref->prop_index)->enemy)
				{
					if (distance_squared3d(&state->body_position, target_point) < enemy_radius * enemy_radius)
					{
						if (prop_get(prop_ref->prop_index)->player)
						{
							enemy_count += 10;
						}
						else if (state->vehicle_index != NONE)
						{
							enemy_count += 5;
						}
						else if (prop_get(prop_ref->prop_index)->actor_index != NONE)
						{
							long prop_actor_index = prop_get(prop_ref->prop_index)->actor_index;

							if ((unsigned short)enemy_actor_count < MAXIMUM_COLLATERAL_DAMAGE_ENEMY_ACTORS)
							{
								enemy_actor_indices[enemy_actor_count++] = prop_actor_index;
							}

							if (prop_get(prop_ref->prop_index)->swarm)
							{
								actor_datum *prop_actor = actor_get(prop_actor_index);

								enemy_count += prop_actor->meta.swarm_unit_count;
							}
							else
							{
								enemy_count++;
							}
						}
					}
				}
				else if (collateral_damage_radius > 0.0f &&
					distance_squared3d(&state->body_position, target_point) < collateral_damage_radius * collateral_damage_radius)
				{
					result = false;
					break;
				}
			}
		}
	}

	if (enemy_radius > 0.0f && actor->target.target_prop_index != NONE)
	{
		prop_ref_datum *target_prop_ref = prop_ref_get(actor->target.target_prop_index);
		long target_actor_index = prop_get(target_prop_ref->prop_index)->actor_index;

		if (target_actor_index != NONE && true)
		{
			actor_nearby_actors_iterator iterator;
			actor_datum *enemy_actor;

			actor_nearby_actors_iterator_new(target_prop_ref->actor_index, &iterator, _actor_nearby_actors_friends);

			while ((enemy_actor = actor_nearby_actors_iterator_next(&iterator)) != NULL)
			{
				bool already_counted = false;
				short index;

				for (index = 0; index < enemy_actor_count; index++)
				{
					if (enemy_actor_indices[index] == iterator.index)
					{
						already_counted = true;
						break;
					}
				}

				if (!already_counted &&
					distance_squared3d(&enemy_actor->input.position.body_position, target_point) < enemy_radius * enemy_radius)
				{
					if (enemy_actor->meta.swarm)
					{
						enemy_count += enemy_actor->meta.swarm_unit_count;
					}
					else
					{
						enemy_count++;
					}
				}
			}
		}
	}

	if (result && collateral_damage_radius > 0.0f)
	{
		actor_nearby_actors_iterator iterator;
		actor_datum *friend_actor;

		actor_nearby_actors_iterator_new(actor_index, &iterator, _actor_nearby_actors_friends);

		while ((friend_actor = actor_nearby_actors_iterator_next(&iterator)) != NULL)
		{
			if (distance_squared3d(&friend_actor->input.position.body_position, target_point) < collateral_damage_radius * collateral_damage_radius)
			{
				result = false;
				break;
			}
		}
	}

	if (enemy_count_reference)
	{
		*enemy_count_reference = enemy_count;
	}

	return result;
}

bool actor_combat_plan_grenade_trajectory(long actor_index, short trajectory_type, real_point3d const *grenade_target, long grenade_target_prop_index, long grenade_ignore_object_index)
{
	actor_datum *actor = actor_get(actor_index);
	character_grenade_properties *grenade_properties = actor_grenade_properties_get(actor_index);
	real_point3d origin;
	real_vector3d vector_to_target;

	if (!grenade_properties)
	{
		return false;
	}

	bool result = false;

	vector_from_points3d(&actor->input.position.body_position, grenade_target, &vector_to_target);
	if (normalize2d((real_vector2d *)&vector_to_target) == 0.0f)
	{
		*(real_vector2d *)&vector_to_target = *(real_vector2d *)&actor->input.facing_vector;
	}
	vector_to_target.k = 0.0f;

	origin = actor->input.position.head_position;

	{
		real_vector3d aim_vector;
		real aim_speed;
		real arc_time;
		real_vector3d arc_initial_velocity;
		real arc_acceleration;

		if (actor_combat_build_grenade_trajectory(
				grenade_properties->grenade_type,
				&origin,
				grenade_properties->grenade_maximum_velocity,
				grenade_target,
				NULL,
				false,
				&aim_vector,
				&aim_speed,
				&arc_time,
				&arc_initial_velocity,
				&arc_acceleration) &&
			ai_test_ballistic_line_of_fire(
				actor_index,
				&origin,
				arc_time,
				&arc_initial_velocity,
				arc_acceleration,
				grenade_ignore_object_index,
				actor->input.vehicle_index != NONE))
		{
			actor->control.grenade_current_target = *grenade_target;
			actor->control.grenade_current_prop_index = grenade_target_prop_index;
			actor->control.grenade_current_ignore_object_index = grenade_ignore_object_index;
			actor->control.grenade_current_aim_vector = aim_vector;
			actor->control.grenade_current_aim_speed = aim_speed;
			actor->control.grenade_current_lob = false;
			result = true;
		}
	}

	return result;
}
