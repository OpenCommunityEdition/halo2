/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- prototypes */

bool actor_look_valid_look_vector(real yaw_deviation, real *look_delta_deviations, real_vector3d *facing_vector, real_vector3d *aiming_vector, real_vector3d *attempted_looking_vector);

/* ---------- code */

bool actor_look_valid_look_vector( // static, but nothing calls it yet
	real yaw_deviation,
	real *look_delta_deviations,
	real_vector3d *facing_vector,
	real_vector3d *aiming_vector,
	real_vector3d *attempted_looking_vector)
{
	real_vector2d looking_vector2d = *(real_vector2d *)attempted_looking_vector;
	real_vector2d aiming_vector2d = *(real_vector2d *)aiming_vector;
	bool valid = false;

	if (normalize2d(&looking_vector2d) > 0.0f &&
		dot_product2d(&looking_vector2d, (real_vector2d *)facing_vector) > yaw_deviation &&
		normalize2d(&aiming_vector2d) > 0.0f)
	{
		bool right = cross_product2d(&looking_vector2d, &aiming_vector2d) > 0.0f;

		if (dot_product2d(&looking_vector2d, &aiming_vector2d) > look_delta_deviations[right])
		{
			valid = true;
		}
	}

	return valid;
}
