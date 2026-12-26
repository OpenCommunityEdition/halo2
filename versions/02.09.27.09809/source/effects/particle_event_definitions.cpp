/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/particle_event_definitions.h"
#ifdef TAG_BUILD
#include "render/render_debug.h"
#endif

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\effects\\particle_event_definitions.cpp"

/* ---------- public code */

void c_particle_collision_event::initialize(real_point3d const *position, real_vector3d const *direction, real_vector3d const *normal, c_global_material_type material_type)
{
	match_assert(THIS_FILE, 210, position != NULL);
	match_assert(THIS_FILE, 211, direction != NULL);
	match_assert(THIS_FILE, 212, normal != NULL);

	real_vector3d forward = *direction;

	normalize3d_with_default(&forward, global_down3d);

	m_material_type = material_type;
	m_collision_point = *position;
	m_collision_forward = forward;
	m_collision_normal = *normal;
}

#ifdef TAG_BUILD
/* Nothing calls it any more. */
/* blam.exe has a member function here that returns the long at +0x10 of its object. Nothing calls it and no map names it: class and names are unknown. */
struct s_particle_event_unknown
{
	long get_unknown10() const;

	long unknown0[4];
	long unknown10;
};

long s_particle_event_unknown::get_unknown10() const
{
	return unknown10;
}

void particle_event_render_debug_point(real_point3d const *point)
{
	render_debug_point(true, point, 0.5f, global_real_argb_cyan);
}

/* blam.exe has this function here. Nothing calls it and no map names it: name and parameters are unknown. */
void particle_event_unknown0(void)
{
}
#endif
