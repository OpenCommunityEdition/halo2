/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/xbox/rasterizer_xbox_bitmaps.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include <xtl.h>
#include <xgraphics.h>

/* ---------- prototypes */

void rasterizer_palette_delete(void *hardware_palette);

/* ---------- code */

void rasterizer_default_bitmaps_dispose(void)
{
	if (rasterizer_globals.default_2d_bitmap_hardware_format)
	{
		rasterizer_deallocate_texture(rasterizer_globals.default_2d_bitmap_hardware_format);
		rasterizer_globals.default_2d_bitmap_hardware_format= NULL;
	}

	if (rasterizer_globals.default_3d_bitmap_hardware_format)
	{
		rasterizer_deallocate_texture(rasterizer_globals.default_3d_bitmap_hardware_format);
		rasterizer_globals.default_3d_bitmap_hardware_format= NULL;
	}

	if (rasterizer_globals.default_cm_bitmap_hardware_format)
	{
		rasterizer_deallocate_texture(rasterizer_globals.default_cm_bitmap_hardware_format);
		rasterizer_globals.default_cm_bitmap_hardware_format= NULL;
	}
}

void rasterizer_palette_delete(void *hardware_palette)
{
	if (hardware_palette)
	{
		rasterizer_deallocate_palette(hardware_palette);
	}
}
