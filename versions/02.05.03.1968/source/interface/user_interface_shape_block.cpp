/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface_shape_block.h"
#include "interface/user_interface_utilities.h"
#include "math/color_math.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "rasterizer/xbox/rasterizer_xbox_debug.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\interface\\user_interface_shape_block.cpp"

enum
{
	k_maximum_points_per_shape = 16
};

/* ---------- public code */

c_shape_widget::c_shape_widget(s_shape_block_reference *tag_block) :
	c_user_interface_widget(_widget_type_shape, 0),
	m_tag_block(tag_block)
{
	if (m_tag_block)
	{
		m_animation_index = m_tag_block->animation_index - 1;
	}
}

void c_shape_widget::render(rectangle2d const *window_bounds)
{
	if (m_tag_block)
	{
		match_assert(THIS_FILE, 35, m_tag_block->point_blocks.count<=k_maximum_points_per_shape);

		point2d *points = (point2d *)m_tag_block->point_blocks.address;
		real alpha = get_render_alpha();
		real_argb_color color;
		real depth;
		real_point3d offset;
		real_point3d point;
		point2d screen_points[k_maximum_points_per_shape + 1];
		long i;

		color.alpha = alpha * m_tag_block->color.alpha;
		color.red = m_tag_block->color.red;
		color.green = m_tag_block->color.green;
		color.blue = m_tag_block->color.blue;
		depth = get_rendered_depth();
		get_current_animated_position(&offset);

		for (i = 0; i < m_tag_block->point_blocks.count; i++)
		{
			point.x = points[i].x + offset.x;
			point.y = points[i].y + offset.y;
			point.z = depth + offset.z;
			user_interface_transform_real_point3d(&point, window_bounds);
			screen_points[i].x = (short)point.x;
			screen_points[i].y = (short)point.y;
		}

		point.x = points[0].x + offset.x;
		point.y = points[0].y + offset.y;
		point.z = depth + offset.z;
		user_interface_transform_real_point3d(&point, window_bounds);
		screen_points[i].x = (short)point.x;
		screen_points[i].y = (short)point.y;
		i++;

		rasterizer_debug_immediate_begin_screenspace();
		rasterizer_debug_immediate_linestrip_screenspace(screen_points, (short)i, &color.rgb);
		rasterizer_debug_immediate_end_screenspace();
	}
}

long c_shape_widget::get_intro_animation_delay_milliseconds()
{
	return m_tag_block ? m_tag_block->intro_animation_delay_milliseconds : c_user_interface_widget::get_intro_animation_delay_milliseconds();
}
