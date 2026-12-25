/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/lights.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/rasterizer_lights.h"
#include "rasterizer/xbox/rasterizer_xbox_targets.h"
#include <xtl.h>

/* ---------- code */

bool rasterizer_light_visible(long light_index, light_state const *state, light_definition const *definition, light_geometry const *geometry)
{
	bool visible = true;

	if (TEST_BIT(definition->flags, _light_only_in_dynamic_environment_map_bit) && global_window_parameters.rasterizer_target != _rasterizer_window_target_dynamic_environment_map)
	{
		visible = false;
	}

	return visible;
}
