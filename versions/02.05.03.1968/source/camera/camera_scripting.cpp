/* ---------- headers */

#include "cseries/cseries.h"
#include "camera/camera_scripting.h"
#include "math/real_math.h"

/* ---------- types */

/* Moves along a path in a given time, with a different velocity at each end. */
class c_camera_pan_navigator
{
public:
	bool set_parameters(real total_time, real ease_in_time, real ease_out_time, real start_velocity_scale, real end_velocity_scale);
	real evaluate(long current_tick_count);

private:
	real m_a;
	real m_x;
	real m_magic_a;
	real m_magic_b;
	short m_ease_in_ticks;
	short m_ease_out_ticks;
	short m_total_ticks;
	bool m_initialized;
};

/* ---------- public code */

real c_camera_pan_navigator::evaluate(long current_tick_count)
{
	real t = 1.0f;

	if (m_initialized)
	{
		real_vector3d velocity_vector;
		real_vector3d t2_vector;
		real_vector3d acceleration_vector;
		real_vector3d t_vector;

		velocity_vector.i = m_a;
		velocity_vector.j = m_x;
		velocity_vector.k = m_x;
		acceleration_vector.i = m_magic_a;
		acceleration_vector.j = 0.0f;
		acceleration_vector.k = m_magic_b;
		t_vector.i = (real)CLAMP(current_tick_count, 0, m_ease_in_ticks);
		t_vector.j = (real)CLAMP(current_tick_count - m_ease_in_ticks, 0, m_total_ticks - m_ease_out_ticks - m_ease_in_ticks);
		t_vector.k = (real)CLAMP(current_tick_count - (m_total_ticks - m_ease_out_ticks), 0, m_ease_out_ticks);
		t2_vector.i = t_vector.i * t_vector.i;
		t2_vector.j = t_vector.j * t_vector.j;
		t2_vector.k = t_vector.k * t_vector.k;
		t = dot_product3d(&velocity_vector, &t_vector) + dot_product3d(&acceleration_vector, &t2_vector);
	}

	return CLAMP(t, 0.0f, 1.0f);
}

void scripted_camera_set(short camera_point_index, short hs_tick_count, long relative_to_object_index);

void scripted_camera_set_absolute(short camera_point_index, short hs_tick_count)
{
	scripted_camera_set(camera_point_index, hs_tick_count, NONE);
}
