/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/decals.h"
#include "memory/data.h"
#include "rasterizer/rasterizer_decals.h"

/* ---------- globals */

s_data_array *global_decal_data;

/* ---------- code */

void decals_dispose(void)
{
	global_decal_data = NULL;
	rasterizer_decals_dispose();
}
