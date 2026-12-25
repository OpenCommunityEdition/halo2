/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/contrail_definitions.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/xbox/rasterizer_xbox_dynamic_geometry.h"
#include <xtl.h>

/* ---------- constants */

enum
{
	k_screen_quad_vertex_count = 4
};

/* ---------- structures */

struct render_animation;

struct shader
{
	_shader base;
};

/* ---------- prototypes */

void rasterizer_dynamic_unlit_geometry_draw(shader const *shader, bitmap_data const *primary_map, render_animation const *animation, long dynamic_triangle_buffer_index, long dynamic_vertex_buffer_index, long triangle_count, real_point3d const *centroid, unsigned long geometry_flags);
bool screen_quad_build_vertices(void *data, unsigned long size, void *context);

/* ---------- code */

void rasterizer_dynamic_unlit_geometry_draw(
	shader const *shader,
	bitmap_data const *primary_map,
	render_animation const *animation,
	long dynamic_triangle_buffer_index,
	long dynamic_vertex_buffer_index,
	long triangle_count,
	real_point3d const *centroid,
	unsigned long geometry_flags)
{
}

bool screen_quad_build_vertices( // static, but nothing calls it yet
	void *data,
	unsigned long size,
	void *context)
{
	csmemcpy(data, context, k_screen_quad_vertex_count * sizeof(dynamic_screen_vertex));

	return true;
}
