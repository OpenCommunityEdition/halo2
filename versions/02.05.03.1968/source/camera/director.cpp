/* ---------- headers */

#include "cseries/cseries.h"
#include "camera/director.h"
#include "camera/first_person_camera.h"
#include "camera/following_camera.h"
#include "math/real_math.h"
#include <stdio.h>

/* ---------- code */

void director_dispose(void)
{
}

short director_camera_deterministic(long unit_index, real_point3d *position, real_vector3d *forward)
{
	short seat_state;
	short perspective = director_desired_perspective(unit_index, &seat_state);

	if (perspective == _director_perspective_first_person)
	{
		first_person_camera_deterministic(unit_index, position, forward);
	}
	else
	{
		following_camera_deterministic(unit_index, position, forward);
	}

	return perspective;
}

short director_desired_perspective(long unit_index, short *seat_state);
