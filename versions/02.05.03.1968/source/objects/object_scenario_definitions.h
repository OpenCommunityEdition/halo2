#ifndef __OBJECT_SCENARIO_DEFINITIONS_H__
#define __OBJECT_SCENARIO_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "objects/objects.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum e_scenario_object_placement_flags
{
	_scenario_object_placement_not_automatic_bit = 0,
	_scenario_object_placement_not_on_easy_bit,
	_scenario_object_placement_not_on_normal_bit,
	_scenario_object_placement_not_on_hard_bit,
	_scenario_object_placement_editor_lock_type_bit,
	_scenario_object_placement_editor_lock_position_and_rotation_bit,
	_scenario_object_placement_never_bit,
	_scenario_object_placement_editor_lock_name_bit,
	_scenario_object_placement_create_at_rest_bit,
	k_scenario_object_placement_flags_count
};

/* s_scenario_object_datum.transform_flags */
enum
{
	_scenario_object_transform_mirrored_bit = 0,
	k_scenario_object_transform_flags_count
};

enum
{
	k_scenario_object_change_color_count = 4
};

/* ---------- types */

struct scenario_object_palette_entry
{
	tag_reference reference;
	unsigned long unused[8];
};

struct s_scenario_object_header
{
	short palette_entry_index;
	short name_index;
};

struct s_scenario_object_datum
{
	unsigned long placement_flags;
	real_point3d position;
	real_euler_angles3d rotation;
	real scale;
	word transform_flags;
	word manual_bsp_flags;
	unsigned long unused;
};

/* Every kind of object in the scenario starts like this. */
struct s_scenario_object
{
	s_scenario_object_header header;
	s_scenario_object_datum object;
};

/* one for every structure bsp */
struct pathfinding_object_index_list
{
	short bsp_index;
	short pathfinding_object_index;
};

struct s_scenario_object_permutation
{
	string_id variant_name;
	unsigned long active_change_color_flags;
	pixel32 change_colors[k_scenario_object_change_color_count];
	unsigned long unused[3];
};

struct s_scenario_object_with_permutation
{
	s_scenario_object_header header;
	s_scenario_object_datum object;
	s_scenario_object_permutation permutation;
};

#endif // __OBJECT_SCENARIO_DEFINITIONS_H__
