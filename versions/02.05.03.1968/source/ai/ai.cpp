/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai.h"
#include "ai/ai_debug.h"
#include "ai/ai_profile.h"
#include "math/real_math.h"
#include "objects/object_types.h"
#include "units/bipeds.h"

/* ---------- constants */

enum
{
	k_maximum_line_of_fire_pills = 32,
	k_maximum_releasable_squads = 256,
	k_maximum_ai_scratch_buffers = 2
};

/* ---------- types */

struct line_of_fire_pill
{
#ifdef DEBUG
	bool hit;
#endif
	bool sphere;
	real_point3d point;
	real_vector3d axis;
	long prop_ref_index;
	long object_index;
	real radius;
};

/* ---------- prototypes */

short ai_find_line_of_fire_friend_pills(long actor_index, short max_pill_count, line_of_fire_pill *pills); // static, not matched yet
void ai_generate_line_of_fire_pill(long unit_index, long prop_index, line_of_fire_pill *pill);
void ai_handle_squad_editing(void);

/* ---------- code */

bool ai_test_line_of_fire(long actor_index, long ignore_unit_index, real_point3d const *origin, real_vector3d const *vector, long *prop_index_reference)
{
	line_of_fire_pill pills[k_maximum_line_of_fire_pills];
	bool clear_line_of_fire = true;
	long intersected_prop = NONE;

	ai_profile.meters[_ai_meter_line_of_fire].current_count += 1;

	short pill_count = ai_find_line_of_fire_friend_pills(actor_index, k_maximum_line_of_fire_pills, pills);
	short pill_index;
	for (pill_index = 0; pill_index < pill_count; pill_index++)
	{
		bool intersected = false;
		if (pills[pill_index].object_index == ignore_unit_index)
		{
			continue;
		}

		if (pills[pill_index].sphere)
		{
			/* the cast and its parentheses are needed for the match */
			intersected = fast_vector_intersects_sphere(origin, vector, &pills[pill_index].point, (real)(pills[pill_index].radius));
		}
		else
		{
			intersected = vector_intersects_pill3d(origin, vector, &pills[pill_index].point, &pills[pill_index].axis, pills[pill_index].radius);
		}

		if (intersected)
		{
			clear_line_of_fire = false;
			intersected_prop = pills[pill_index].prop_ref_index;
#ifdef DEBUG
			pills[pill_index].hit = true;
#endif
			break;
		}
	}

#ifdef DEBUG
	if (ai_debug.render_lineoffire)
	{
		ai_debug_lineoffire_new((real_point3d *)origin, (real_vector3d *)vector);
		for (pill_index = 0; pill_index < pill_count; pill_index++)
		{
			ai_debug_lineoffire_addpill(&pills[pill_index].point, &pills[pill_index].axis, pills[pill_index].radius, pills[pill_index].hit);
		}
		ai_debug_lineoffire_success(clear_line_of_fire);
	}
#endif

	if (prop_index_reference != NULL)
	{
		*prop_index_reference = intersected_prop;
	}

	return clear_line_of_fire;
}

void ai_generate_line_of_fire_pill(long unit_index, long prop_index, line_of_fire_pill *pill) // static, but nothing calls it yet
{
	real biped_height;
	real biped_width;
	biped_get_physics_pill(unit_index, &pill->point, &biped_height, &biped_width);
	pill->sphere = (biped_height == 0.0f);
	set_real_vector3d(&pill->axis, 0.0f, 0.0f, biped_height);
	pill->radius = biped_width + 0.15f;
	pill->prop_ref_index = prop_index;
	pill->object_index = unit_index;
#ifdef DEBUG
	pill->hit = false;
#endif
}

void ai_handle_squad_addition(long squad_index)
{
	ai_handle_squad_editing();
}

void ai_handle_squad_deletion(unsigned long const *deleted_squads_bit_vector)
{
	ai_handle_squad_editing();
}

void ai_handle_squad_group_addition(long squad_group_index)
{
	ai_handle_squad_editing();
}

void ai_handle_squad_group_deletion(unsigned long const *deleted_squad_groups_bitvector)
{
	ai_handle_squad_editing();
}

void ai_handle_zone_addition(long new_zone_index)
{
}

void ai_handle_zone_deletion(unsigned long const *deleted_zones_bit_vector)
{
}

/* these two functions are not optimized in the release version either */
#pragma optimize("", off)
#pragma optimize("", on)
