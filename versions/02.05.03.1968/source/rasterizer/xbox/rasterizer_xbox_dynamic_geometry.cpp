/* ---------- headers */

#include "cseries/cseries.h"
#include <xtl.h>

/* ---------- prototypes */

void rasterizer_dynamic_geometry_initialize(void);
bool rasterizer_dynamic_geometry_draw_indexed_submit(long geometry_index, long index_count, unsigned short *indices);
bool rasterizer_dynamic_geometry_delete(long geometry_index);

/* ---------- public code */

void rasterizer_dynamic_geometry_initialize(void)
{
}

bool rasterizer_dynamic_geometry_draw_indexed_submit(
	long geometry_index,
	long index_count,
	unsigned short *indices)
{
	return false;
}

bool rasterizer_dynamic_geometry_delete(
	long geometry_index)
{
	return false;
}
