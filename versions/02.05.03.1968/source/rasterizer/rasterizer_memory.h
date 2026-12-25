#ifndef __RASTERIZER_MEMORY_H__
#define __RASTERIZER_MEMORY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_rasterizer_memory_pool
{
	_rasterizer_memory_pool_CPU = 0,
	_rasterizer_memory_pool_GPU,

	k_number_of_rasterizer_memory_pools
};

/* ---------- prototypes */

void *rasterizer_memory_get(long designator);
void rasterizer_memory_flush_cache(void);
long rasterizer_memory_allocate(long pool, long element_count, long element_size);
void rasterizer_memory_reset(bool);
void rasterizer_memory_initialize(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct rasterizer_vertex_buffer;
struct s_rasterizer_memory_cost;

void rasterizer_memory_set_cost(s_rasterizer_memory_cost *cost, real cost_scale, long CPU_memory_in_bytes, long GPU_memory_in_bytes, real GPU_frontend_cost);
void rasterizer_memory_zero_cost(s_rasterizer_memory_cost *result);
void rasterizer_memory_add_cost(s_rasterizer_memory_cost const *cost, s_rasterizer_memory_cost *result);
void rasterizer_memory_add_cost_difference(s_rasterizer_memory_cost const *higher_cost, s_rasterizer_memory_cost const *lower_cost, s_rasterizer_memory_cost *result);
bool rasterizer_memory_compare_costs(s_rasterizer_memory_cost const *cost, s_rasterizer_memory_cost const *target_cost, bool ignore_GPU_frontend_cost);
long rasterizer_memory_bytes_remaining(long pool);
real rasterizer_memory_GPU_frontend_remaining(void);
void rasterizer_memory_GPU_frontend_allocate_from_cost(s_rasterizer_memory_cost const *cost);
long rasterizer_memory_allocate_vertex_buffer(long, long, long, long);
void *rasterizer_memory_allocate_from_CPU_puddle(long element_count, long element_size);
rasterizer_vertex_buffer *rasterizer_memory_get_vertex_buffer(long vertex_buffer_index);
void *rasterizer_memory_get_vertex_buffer_data(long vertex_buffer_index);

#endif // __RASTERIZER_MEMORY_H__
