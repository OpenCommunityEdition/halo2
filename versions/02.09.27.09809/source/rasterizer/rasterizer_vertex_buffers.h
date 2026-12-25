#ifndef __RASTERIZER_VERTEX_BUFFERS_H__
#define __RASTERIZER_VERTEX_BUFFERS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

#include "cseries/system_headers.h"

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
#ifdef _XBOX
	D3DVertexBuffer local_d3d_vertex_buffer;
#else
	unsigned long local_d3d_vertex_buffer[3]; // only the Xbox has it here, but the size is part of the tags
#endif
};

/* ---------- prototypes */

bool rasterizer_vertex_buffer_in_use(rasterizer_vertex_buffer *vertex_buffer);
void rasterizer_vertex_buffer_block_until_idle(rasterizer_vertex_buffer *vertex_buffer);
void rasterizer_vertex_buffer_register(rasterizer_vertex_buffer *vertex_buffer, void *actual_vertex_data, bool block_until_not_busy);
bool rasterizer_vertex_buffer_valid_range(rasterizer_vertex_buffer const *vertex_buffer, long first_vertex_index, long vertex_count);

#endif // __RASTERIZER_VERTEX_BUFFERS_H__
