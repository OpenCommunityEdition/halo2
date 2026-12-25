/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface_widget.h"
#include "math/integer_math.h"
#include "math/real_math.h"

/* ---------- public code */

void c_user_interface_widget::dispose(void)
{
	for (c_user_interface_widget *child = get_children(); child != NULL; child = child->get_next())
	{
		child->dispose();
	}
}

void c_user_interface_widget::render(rectangle2d const *window_bounds)
{
}

long c_user_interface_widget::get_intro_animation_delay_milliseconds(void)
{
	return 0;
}

real c_user_interface_widget::get_rendered_depth(void)
{
	real_point3d position;
	get_current_animated_position(&position);
	return position.z;
}

void c_user_interface_widget::received_focus(void)
{
}

void c_user_interface_widget::lost_focus(void)
{
}
