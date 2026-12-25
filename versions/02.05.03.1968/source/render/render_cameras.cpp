/* ---------- headers */

#include "cseries/cseries.h"
#include "math/integer_math.h"
#include "rasterizer/rasterizer_globals.h"
#include "render/render_cameras.h"

/* ---------- public code */

void render_view_compute_fullscreen_bounds(rectangle2d *viewport_bounds, rectangle2d *window_bounds)
{
	rasterizer_get_screen_bounds(viewport_bounds);
	rasterizer_get_frame_bounds(window_bounds);
}
