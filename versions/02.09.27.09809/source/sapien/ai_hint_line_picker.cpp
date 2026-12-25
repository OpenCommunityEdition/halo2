/* ---------- headers */

#include "stdafx.h"
#include "sapien/ai_hint_line_picker.h"

#include "ai/path.h"
#include "sapien/create_tool_cursor.h"
#include "sapien/game_object_orientation.h"

/* ---------- constants */

#define THIS_FILE ".\\ai_hint_line_picker.cpp"

/* ---------- code */

bool c_ai_hint_line_picker::initialize_object(long object_index, editor_collision_result const &collision) const
{
	long hint_index = add_hint();

	if (hint_index != NONE)
	{
		bool initialized_successfully = m_collection.set_block_index(object_index, &user_hint_line_segment_block, hint_index);

		match_warn(THIS_FILE, 239, initialized_successfully);

		ai_point3d *points = &get_hint(hint_index)->point0;

		for (long i = 0; i < 2; i++)
		{
			converter<ai_point3d, real_point3d>::set_t_from_u(collision.point, &points[i]);
		}
	}

	return hint_index != NONE;
}
