/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer_dynamic_reflect.h"
#include <xtl.h>

/* ---------- prototypes */

bool rasterizer_dynamic_reflect_rendering_enabled(void);
bool rasterizer_dynamic_reflect_filtering_enabled(void);
void rasterizer_dynamic_reflect_clear_camera_position(void);

/* ---------- globals */

static bool dynamic_reflect_rendering_enabled;
static bool dynamic_reflect_filtering_enabled;
static real_point3d dynamic_reflect_camera_position;
static long dynamic_reflect_camera_object_index;

/* ---------- public code */

void rasterizer_dynamic_reflect_set_state(bool rendering_enabled, bool filtering_enabled)
{
	dynamic_reflect_rendering_enabled = rendering_enabled;
	dynamic_reflect_filtering_enabled = filtering_enabled;
}

bool rasterizer_dynamic_reflect_rendering_enabled(void)
{
	return dynamic_reflect_rendering_enabled;
}

bool rasterizer_dynamic_reflect_filtering_enabled(void)
{
	return dynamic_reflect_filtering_enabled;
}

void rasterizer_dynamic_reflect_clear_camera_position(void)
{
	dynamic_reflect_camera_position = *global_origin3d;
	dynamic_reflect_camera_object_index = NONE;
}

long rasterizer_dynamic_reflect_get_camera_object(void)
{
	return dynamic_reflect_camera_object_index;
}

bool rasterizer_dynamic_reflect_initialize(void)
{
	rasterizer_dynamic_reflect_clear_camera_position();

	return true;
}
