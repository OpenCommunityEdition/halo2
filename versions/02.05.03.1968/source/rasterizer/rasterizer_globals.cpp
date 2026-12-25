/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/rasterizer_globals.h"
#include <math.h>

/* ---------- globals */

s_rasterizer_globals rasterizer_globals;

/* ---------- public code */

__int64 rasterizer_get_vblank_index(void)
{
	return rasterizer_globals.vblank_index;
}
