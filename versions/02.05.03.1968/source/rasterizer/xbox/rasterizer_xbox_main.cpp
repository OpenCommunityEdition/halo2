/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/debug_memory.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/rasterizer_transparent_geometry.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include <xtl.h>
#include <xgraphics.h>
#include <xmmintrin.h>

/* ---------- prototypes */

void rasterizer_dump_surface_to_file(void const *surface, char *file_name, rectangle2d *bounds);

/* ---------- globals */

static short current_stencil_mode= NONE;
D3DDevice *global_d3d_device;
static DWORD last_swap_index;

/* ---------- code */

bool rasterizer_is_initialized(void)
{
	return global_d3d_device != NULL;
}

void rasterizer_set_vblank_callback(rasterizer_vblank_proc vblank_proc)
{
	IDirect3DDevice8_SetVerticalBlankCallback(global_d3d_device, (D3DVBLANKCALLBACK)vblank_proc);
}

void rasterizer_set_wait_callback(rasterizer_wait_proc wait_proc)
{
	IDirect3DDevice8_SetWaitCallback(global_d3d_device, wait_proc);
}

bool rasterizer_wait_complete(void)
{
	bool pending= IDirect3DDevice8_GetPushDistance(global_d3d_device, D3DDISTANCE_FENCES_TOWAIT) > 0;

	return !pending;
}

long rasterizer_vblank_callback(void const *data)
{
	D3DVBLANKDATA const *vblank_data= (D3DVBLANKDATA const *)data;
	long vblanks_since_swap= 0;

	rasterizer_globals.vblank_index++;
	if (vblank_data->Swap != last_swap_index)
	{
		vblanks_since_swap= (long)(rasterizer_globals.vblank_index - rasterizer_globals.last_swap_vblank_index);
		rasterizer_globals.last_swap_vblank_index= rasterizer_globals.vblank_index;
		last_swap_index= vblank_data->Swap;
	}

	return vblanks_since_swap;
}

void rasterizer_hud_begin(void)
{
}

void rasterizer_hud_end(void)
{
}

void rasterizer_ui_begin(void)
{
}

void rasterizer_ui_end(void)
{
}

short rasterizer_get_stencil_mode(void)
{
	return current_stencil_mode;
}

void rasterizer_dump_surface_to_file(void const *surface, char *file_name, rectangle2d *bounds)
{
}

unsigned long rasterizer_insert_fence(void)
{
	return global_d3d_device->InsertFence();
}

void rasterizer_block_on_fence(unsigned long fence)
{
	global_d3d_device->BlockOnFence(fence);
}

long rasterizer_build_hack_palette(unsigned long *palette_data)
{
	long palette_index= NONE;

	return palette_index;
}

#ifdef DEBUG

void xbox_memory_consumer_end(void)
{
	debug_xbox_memory_consumer("", "", 0);
}

#endif
