/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tool/lightmaps/lightmap_datum.h"

/* ---------- code */

bool c_lightmap_datum::has_texture()
{
	return false;
}

bool c_per_pixel_lightmap_datum::has_texture()
{
	return true;
}

c_per_vertex_lightmap_datum::~c_per_vertex_lightmap_datum()
{
}
