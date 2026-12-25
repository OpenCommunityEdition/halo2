/* ---------- headers */

#include "stdafx.h"
#include "sapien/cinematic_toolbox.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "sapien/create_tool_cursor.h"
#include "sapien/editor_renderer.h"
#include "sapien/game_view_interface.h"
#include "units/units.h"

/* ---------- code */

short name_index_from_screen_point(point2d const &point, bool units_only)
{
	short name_index = NONE;
	real_point3d origin;
	real_vector3d vector;
	editor_collision_result collision;

	global_game_view->inverse_transform_screen_point(point, &origin, &vector);

	if (editor_collision_test_vector(&origin, &vector, FLAG(_editor_collision_ignore_collision_planes_bit) | FLAG(_editor_collision_all_objects_bit), NONE, &collision)
		&& collision.object_index != NONE
		&& (!units_only || unit_try_and_get(collision.object_index)))
	{
		name_index = name_index_from_object_index(collision.object_index);
	}

	return name_index;
}
