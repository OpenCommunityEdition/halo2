#ifndef __RASTERIZER_VERTEX_BUFFERS_H__
#define __RASTERIZER_VERTEX_BUFFERS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

#include <xtl.h>

/* ---------- types */

struct rasterizer_vertex_buffer
{
	byte type;
	byte stride;
	word count;
	long actual_vertex_offset_bytes;
	long default_vertex_offset_bytes;
	void *base_address;
	void *hardware_format;
	D3DVertexBuffer local_d3d_vertex_buffer;
};

/* ---------- prototypes */

void rasterizer_vertex_buffer_register(rasterizer_vertex_buffer *vertex_buffer, void *actual_vertex_data, bool block_until_not_busy);
bool rasterizer_vertex_buffer_valid_range(rasterizer_vertex_buffer const *vertex_buffer, long first_vertex_index, long vertex_count);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct rasterizer_vertex_declaration;

long rasterizer_vertex_buffer_get_stride(rasterizer_vertex_buffer const *);
long rasterizer_vertex_buffer_get_size(rasterizer_vertex_buffer const *vertex_buffer);
bool rasterizer_vertex_buffer_new(rasterizer_vertex_buffer *vertex_buffer, rasterizer_vertex_declaration const *declaration, long count, long actual_vertex_offset_bytes, long default_vertex_offset_bytes, bool cpu_access, void const *vertex_data, long vertex_data_size, long flags);
bool rasterizer_vertex_buffer_write_vertices(rasterizer_vertex_buffer *vertex_buffer, long first_vertex_index, long vertex_count, void const *vertex_data, long vertex_data_size);
void rasterizer_vertex_buffer_delete(rasterizer_vertex_buffer *vertex_buffer);

#endif // __RASTERIZER_VERTEX_BUFFERS_H__
