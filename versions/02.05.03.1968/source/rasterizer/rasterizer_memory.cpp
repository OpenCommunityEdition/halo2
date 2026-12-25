/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/rasterizer_memory.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include <math.h>

/* ---------- constants */

enum
{
	k_rasterizer_memory_block_size_in_bytes = 64,
	k_rasterizer_CPU_memory_pool_size_in_bytes = 0x27000,
	k_rasterizer_CPU_puddle_size_in_bytes = 1,
	k_rasterizer_GPU_memory_pool_count = 1,
	k_rasterizer_vertex_buffer_pool_size = 768
};

/* ---------- types */

struct s_rasterizer_memory_globals
{
	bool initialized;
	long unknown4; /* 0x04 */
	long CPU_memory_pool_size;
	byte CPU_memory_pool[k_rasterizer_CPU_memory_pool_size_in_bytes];
	long CPU_puddle_size;
	byte CPU_puddle[k_rasterizer_CPU_puddle_size_in_bytes];
	long GPU_memory_pool_index;
	long GPU_memory_pool_size;
	long GPU_memory_pool_size_max;
	byte unknown27020[0x18]; /* 0x27020 */
	bool GPU_cache_dirty;
	real GPU_frontend_remaining;
	long vertex_buffer_index;
	rasterizer_vertex_buffer vertex_buffers[k_rasterizer_vertex_buffer_pool_size];
};

/* ---------- globals */

static s_rasterizer_memory_globals rasterizer_memory_globals;

/* ---------- public code */

void rasterizer_memory_flush_cache(
	void)
{
	if (rasterizer_memory_globals.GPU_cache_dirty)
	{
		__asm wbinvd
		rasterizer_memory_globals.GPU_cache_dirty= false;
	}
}
