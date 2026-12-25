/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "objects/object_lights.h"

/* ---------- code */

void light_particle(real_point3d const *point, real_rgb_color *light_color, real_rgb_color *diffuse_color, bool block)
{
	*light_color = *global_real_rgb_grey;
	*diffuse_color = *global_real_rgb_grey;
}
