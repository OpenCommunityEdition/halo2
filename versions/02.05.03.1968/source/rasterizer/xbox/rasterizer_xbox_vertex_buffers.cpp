/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include "rasterizer/xbox/rasterizer_xbox_vertex_buffers.h"
#include <xtl.h>

/* ---------- structures */

struct triangle_buffer
{
	short type;
	long count;
	void const *triangles;
	void *hardware_format;
};

/* ---------- prototypes */

void rasterizer_triangle_buffer_delete(triangle_buffer *triangle_buffer);
void rasterizer_index_buffer_delete(void *index_buffer);

/* ---------- public code */

bool rasterizer_vertex_buffer_offsets_available(
	void)
{
	return true;
}

void rasterizer_triangle_buffer_delete(
	triangle_buffer *triangle_buffer)
{
	if (triangle_buffer && triangle_buffer->hardware_format)
	{
		if (triangle_buffer->hardware_format)
		{
			IDirect3DIndexBuffer8_Release((IDirect3DIndexBuffer8 *)triangle_buffer->hardware_format);
			triangle_buffer->hardware_format= NULL;
		}
	}
}

void rasterizer_index_buffer_delete(
	void *index_buffer)
{
	if (global_d3d_device && index_buffer)
	{
		if (index_buffer)
		{
			IDirect3DIndexBuffer8_Release((IDirect3DIndexBuffer8 *)index_buffer);
			index_buffer= NULL;
		}
	}
}
