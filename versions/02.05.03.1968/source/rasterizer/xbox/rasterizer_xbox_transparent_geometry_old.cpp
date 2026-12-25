/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/xbox/rasterizer_xbox_shader_submit.h"
#include "rasterizer/xbox/rasterizer_xbox_transparent_geometry_old.h"
#include <xtl.h>

/* ---------- public code */

void rasterizer_transparent_geometry_nodes_end(void)
{
	rasterizer_submit_renderstate(D3DRS_STIPPLEENABLE, FALSE);
	rasterizer_submit_stipple(1.0f);
}
