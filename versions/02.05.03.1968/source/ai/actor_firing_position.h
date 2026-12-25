#ifndef __ACTOR_FIRING_POSITION_H__
#define __ACTOR_FIRING_POSITION_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/firing_positions.h"
#include "math/real_math.h"

/* ---------- forward declarations */

struct path_state;

/* ---------- prototypes */

union real_point3d;

bool actor_nearby_firing_positions(long, real_point3d *, long);
firing_position_ref actor_select_firing_position(long actor_index, firing_position_evaluation_context *evaluation_context, firing_position *best_firing_position, long *current_owner, path_state *area_path_state, bool *area_path_state_valid);
firing_position_ref actor_active_select_firing_position(long actor_index, firing_position_evaluation_context *evaluation_context, firing_position *best_firing_position, long *current_owner, path_state *area_path_state, bool *area_path_state_valid);
short actor_get_available_firing_positions(long actor_index, firing_position *fp_array, long max_firing_positions, firing_position_evaluation_context *evaluation_context);
bool firing_position_valid(long, firing_position_ref);
firing_position_ref actor_change_firing_position(long actor_index, firing_position_ref firing_position_index, long previous_owner, path_state *cached_path_state, bool cached_path_state_valid);
firing_position_ref actor_change_firing_position(long actor_index, firing_position_ref firing_position_index, long previous_owner, path_state *cached_path_state, bool cached_path_state_valid, bool start_moving);
void actor_set_current_firing_position(long actor_index, firing_position_ref fpindex);
void actor_discard_firing_position(long actor_index, firing_position_ref firing_position_index, bool temporary);
bool actor_firing_position_discarded(long actor_index, firing_position_ref firing_position_index);
void actor_clear_discarded_firing_positions(long actor_index, bool clear_temporary_only);
firing_position_definition *firing_position_ref_get_definition(firing_position_ref ref);

/* ---------- globals */

extern firing_position_ref FP_REF_NONE;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct actor_datum;
struct firing_position;
struct firing_position_evaluation_context;
struct firing_position_ref;

void actor_set_up_evaluation_context(long actor_index, firing_position_evaluation_context *evaluation_context);
bool squad_get_available_firing_positions(long actor_index, long squad_index, firing_position *fp_array, short *total_count, long max_firing_positions, firing_position_evaluation_context *evaluation_context);
short area_get_available_firing_positions(long actor_index, actor_datum *zone_index, long area_index, long fp_array, firing_position *total_count, short *max_firing_positions, long evaluation_context, firing_position_evaluation_context *area_type);
bool consider_firing_position(long actor_index, actor_datum *actor, firing_position_ref fp_ref, firing_position_evaluation_context *evaluation_context);
void new_firing_position(firing_position_ref fp_index, firing_position *new_fp);
bool area_valid_firing_positions(short zone_index, short area_index, firing_position_ref firing_position_index);
actor_datum *firing_position_get_owner(firing_position_ref fp_ref);
bool null_firing_position_ref(firing_position_ref);

#endif // __ACTOR_FIRING_POSITION_H__
