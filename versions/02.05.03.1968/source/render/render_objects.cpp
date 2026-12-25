/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "render/render_objects.h"

/* ---------- prototypes */

void interpolate_pixel32(pixel32 *current, pixel32 *desired, real maximum_speed);
void interpolate_real_rgb_color(real_rgb_color *current, real_rgb_color *desired, real maximum_speed);

/* ---------- globals */

s_data_array *cached_object_render_states;

/* ---------- code */

void render_objects_initialize_for_new_map(void)
{
	data_make_valid(cached_object_render_states);
}

void render_objects_dispose(void)
{
	cached_object_render_states = NULL;
}

void interpolate_pixel32(pixel32 *current, pixel32 *desired, real maximum_speed) // static, but nothing calls it yet
{
	real_rgb_color current_color;
	real_rgb_color desired_color;

	pixel32_to_real_rgb_color(*current, &current_color);
	pixel32_to_real_rgb_color(*desired, &desired_color);
	interpolate_real_rgb_color(&current_color, &desired_color, maximum_speed);
	*current = real_rgb_color_to_pixel32(&current_color);
}

void interpolate_real_rgb_color(real_rgb_color *current, real_rgb_color *desired, real maximum_speed) // static, but nothing calls it yet
{
	interpolate_scalar(&current->red, desired->red, maximum_speed);
	interpolate_scalar(&current->green, desired->green, maximum_speed);
	interpolate_scalar(&current->blue, desired->blue, maximum_speed);
}
