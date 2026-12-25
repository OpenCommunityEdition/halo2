/* ---------- headers */

#include "cseries/cseries.h"
#include "animations/animation_channel.h"
#include "models/render_model_definitions.h"
#include "units/vehicles.h"

/* ---------- types */

typedef void (*vehicle_animation_channel_callback)(long vehicle_index, render_model_definition const *render_model, c_animation_channel *animation_channel, real scalar_x, real scalar_y, real blend_weight, void *user_data);

/* ---------- code */

void vehicles_initialize_for_new_map(void)
{
}

void vehicles_dispose_from_old_map(void)
{
}

void vehicles_dispose(void)
{
}

bool vehicle_build_update(long vehicle_index, void *buffer, short *offset, short size)
{
	return true;
}

bool vehicle_parse_update(long vehicle_index, void *buffer, short *offset, short size)
{
	return true;
}
