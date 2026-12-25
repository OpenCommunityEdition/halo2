/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "scenario/scenario.h"
#include "scenario/wind.h"
#include "structures/structure_bsp_definitions.h"

/* ---------- constants */

enum
{
	WIND_VARIANCE_BOX_RESOLUTION = 64,
	WIND_VARIANCE_BOX_SCALE = 8,
	NUMBER_OF_WIND_VARIANCE_BOX_CONTROL_POINTS = 8,
	WIND_VARIANCE_RESOLUTION_PER_CONTROL_POINT = 8
};

/* ---------- types */

struct wind_state
{
	bool valid;
	real velocity_variance;
	real_euler_angles2d angular_variance;
	real velocity;
	real_vector3d velocity3d;
};

/* ---------- prototypes */

void wind_variance_get(real_point3d const *position, real_vector3d *wind, real wind_local_variation_rate, real max_magnitude);

/* ---------- globals */

struct
{
	bool initialized;
	real_vector3d variance[3][WIND_VARIANCE_BOX_RESOLUTION];
	short count;
	wind_state wind_states[MAXIMUM_WEATHER_PALETTE_ENTRIES_PER_STRUCTURE];
	long time;
} wind_globals;

/* ---------- public code */

void wind_dispose_from_old_map(void)
{
	wind_globals.initialized = false;
}

void scenario_get_wind(location const *location, real_point3d const *position, real_vector3d *wind_vector, unsigned long flags)
{
	scenario_get_current(location, position, wind_vector, flags | FLAG(_scenario_current_force_no_water_bit));
}

void scenario_get_water_current(location const *location, real_point3d const *position, real_vector3d *wind_vector, unsigned long flags)
{
	scenario_get_current(location, position, wind_vector, flags | FLAG(_scenario_current_force_water_bit));
}

bool scenario_get_current(location const *location, real_point3d const *position, real_vector3d *wind_vector, unsigned long flags);

/* ---------- private code */

void wind_variance_get(real_point3d const *position, real_vector3d *wind, real wind_local_variation_rate, real max_magnitude) // static, but nothing calls it yet
{
	short i;
	real const slope[3] = {0.1f, 0.2f, 0.07f};
	real scale = max_magnitude / 3.0f;

	*wind = *global_zero_vector3d;

	for (i = 0; i < 3; i++)
	{
		short index;
		real time_adjusted_position = (position->n[i] + wind_local_variation_rate * slope[i] * wind_globals.time) * WIND_VARIANCE_BOX_SCALE;

		*(long *)&time_adjusted_position &= LONG_MAX;
		time_adjusted_position += 8388608.0f;
		index = *(long *)&time_adjusted_position & (WIND_VARIANCE_BOX_RESOLUTION - 1);
		wind->i += wind_globals.variance[i][index].i;
		wind->j += wind_globals.variance[i][index].j;
		wind->k += wind_globals.variance[i][index].k;
	}

	wind->i *= scale;
	wind->j *= scale;
	wind->k *= scale;
}
