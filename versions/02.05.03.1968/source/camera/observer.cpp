/* ---------- headers */

#include "cseries/cseries.h"
#include "camera/director.h"
#include "camera/observer.h"
#include "game/players.h"

/* ---------- types */

struct s_observer_derivative
{
	union
	{
		struct
		{
			real_vector3d focus_position;
			real_vector3d focus_offset;
			real_vector2d view_offset;
			real focus_distance;
			real field_of_view;
			real_vector3d rotation;
		};
		real n[k_observer_real_velocities_count];
	};
};

struct s_observer
{
	long header_signature;
	s_observer_command *pending_command;
	s_observer_command last_command;
	bool updated_for_frame;
	bool first_command;
	bool is_relative;
	s_observer_result result;
	union
	{
		struct
		{
			real_point3d focus_position;
			real_vector3d focus_offset;
			real_vector2d view_offset;
			real focus_distance;
			real horizontal_field_of_view;
			real_vector3d forward;
			real_vector3d up;
		};
		real positions[k_observer_real_parameters_count];
	};
	real_matrix4x3 focus_space;
	s_observer_derivative velocities;
	s_observer_derivative accelerations;
	real a[k_observer_real_velocities_count];
	real b[k_observer_real_velocities_count];
	real c[k_observer_real_velocities_count];
	real d[k_observer_real_velocities_count];
	real e[k_observer_real_velocities_count];
	real f[k_observer_real_velocities_count];
	s_observer_derivative displacements;
	long trailer_signature;
};

struct s_observer_globals
{
	real dtime;
	s_observer observers[k_number_of_users];
	bool first_call;
	bool bsp_lightmap_block_requested_for_next_tick;
	bool full_block_requested_for_next_tick;
};

/* ---------- prototypes */

#ifdef DEBUG

s_observer *observer_get(long user_index); // static, not matched yet

#else

#define observer_get(user_index) (&observer_globals.observers[user_index])

#endif

void observer_clear(s_observer *observer); // static, not matched yet
void observer_apply_rotational_displacement(real_vector3d const *rotational_displacement, real_vector3d *forward, real_vector3d *up);
bool observer_collision_test_with_t(real_point3d const *p0, real_point3d const *p1, real *t, bool ignore_media); // static, not matched yet
bool observer_collision_test_differential(real_point3d const *origin, real_point3d const *destination, real_vector3d const *differential_basis, real differential, real *t, bool ignore_media);

/* ---------- globals */

static s_observer_globals observer_globals;

/* ---------- code */

void observer_dispose(void)
{
}

void observer_dispose_from_old_map(void)
{
}

void observer_dispose_from_old_structure_bsp(void)
{
}

void observer_apply_rotational_displacement(real_vector3d const *rotational_displacement, real_vector3d *forward, real_vector3d *up) // static, but nothing calls it yet
{
	real_vector3d axis_of_rotation = *rotational_displacement;
	real theta = normalize3d(&axis_of_rotation);

	if (theta != 0.0f)
	{
		real sine_theta = sine(theta);
		real cosine_theta = cosine(theta);

		rotate_vector_about_axis(forward, &axis_of_rotation, sine_theta, cosine_theta);
		rotate_vector_about_axis(up, &axis_of_rotation, sine_theta, cosine_theta);
	}
}

bool observer_collision_test_differential(real_point3d const *origin, real_point3d const *destination, real_vector3d const *differential_basis, real differential, real *t, bool ignore_media) // static, but nothing calls it yet
{
	real_point3d destination_plus_d;

	point_from_line3d(destination, differential_basis, differential, &destination_plus_d);

	return observer_collision_test_with_t(origin, &destination_plus_d, t, ignore_media);
}

void observer_obsolete_position(long user_index)
{
	s_observer *observer = observer_get(user_index);
	observer_clear(observer);
}
