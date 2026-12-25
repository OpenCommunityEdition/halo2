/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/lruv_cache.h"
#include "rasterizer/rasterizer_vertex_definitions.h"
#include "rasterizer/xbox/rasterizer_xbox_shader_submit.h"
#include "rasterizer/xbox/rasterizer_xbox_submit.h"
#include <xtl.h>

/* ---------- constants */

enum
{
	k_maximum_uploaded_shader_blocks = 8,
	k_maximum_vertex_streams = 16,
	k_maximum_submit_textures = 4,
	k_zero_index_error_delay = 5000
};

/* ---------- structures */

struct s_uploaded_shader_block
{
	long block_index;
	long shader_index;
	long classification;
	long start_index;
};

class c_gpu_frontend
{
public:
	c_gpu_frontend();

	void delete_cached_vertex_shader_block(long block_index);
	void set_shader_code(long vertex_shader_index, long vertex_shader_class);
	void set_shader_input_declaration(rasterizer_vertex_declaration const *declaration, long stream_index);
	void disable_streams(void);
	void resolve(void);
	void set_stream_and_declaration(D3DVertexBuffer *vertex_buffer, unsigned long stride, unsigned long offset, rasterizer_vertex_declaration const *declaration);

private:
	long get_shader_start_index(long vertex_shader_index, long vertex_shader_class, bool *shader_cached);
	unsigned long const *get_compiled_shader(unsigned long vertex_shader_index, unsigned long vertex_shader_class, unsigned long *instruction_count);
	void clear_streams(void);
	void build_declarations(D3DVERTEXATTRIBUTEFORMAT *attribute_format);
	void set_stream(D3DVertexBuffer *vertex_buffer, unsigned long stride, unsigned long offset, long stream_index);
	void clear_shader_inputs(void);

	s_uploaded_shader_block m_uploaded_shaders_blocks[k_maximum_uploaded_shader_blocks];
	long m_shader_block_index;
	long m_shader_start_index;
	bool m_shader_dirty;
	rasterizer_vertex_declaration const *m_shader_input_declarations[k_maximum_vertex_streams];
	rasterizer_vertex_declaration const *m_submitted_declarations[k_maximum_vertex_streams];
	D3DVERTEXATTRIBUTEFORMAT m_vertex_attribute_format;
	bool m_declarations_dirty;
	D3DSTREAM_INPUT m_stream_inputs[k_maximum_vertex_streams];
	long m_submitted_stream_count;
	bool m_streams_dirty;
};

struct s_submit_globals
{
	c_gpu_frontend gpu_frontend;
};

struct s_submit_textures
{
	D3DBaseTexture *submitted_textures[k_maximum_submit_textures];
	D3DBaseTexture *desired_textures[k_maximum_submit_textures];
};

/* ---------- prototypes */

void vertex_shader_lruv_delete_block_proc(long block_index);
bool vertex_shader_lruv_locked_block_proc(long block_index);
void rasterizer_submit_declaration(rasterizer_vertex_declaration const *declaration, long stream_index);

/* ---------- globals */

static s_submit_globals submit_globals;
static s_submit_textures submit_textures;

/* ---------- public code */

void vertex_shader_lruv_delete_block_proc(
	long block_index)
{
	submit_globals.gpu_frontend.delete_cached_vertex_shader_block(block_index);
}

bool vertex_shader_lruv_locked_block_proc(
	long block_index)
{
	return false;
}

bool rasterizer_submit_vertex_shader_constant(
	long register_index,
	void const *data,
	unsigned long count)
{
	bool success= true;

	D3DDevice::SetVertexShaderConstantFast(register_index, data, count);

	return success;
}

bool rasterizer_submit_texture(
	unsigned long stage,
	D3DBaseTexture *texture)
{
	bool success= true;

	submit_textures.desired_textures[stage]= texture;

	return success;
}

void rasterizer_submit_stream_and_declaration_flush(
	void)
{
	submit_globals.gpu_frontend.resolve();
}

void rasterizer_submit_declaration(
	rasterizer_vertex_declaration const *declaration,
	long stream_index)
{
	submit_globals.gpu_frontend.set_shader_input_declaration(declaration, stream_index);
}

void rasterizer_submit_stream_and_declaration(
	D3DVertexBuffer *vertex_buffer,
	unsigned long stride,
	unsigned long offset,
	rasterizer_vertex_declaration const *declaration)
{
	submit_globals.gpu_frontend.set_stream_and_declaration(vertex_buffer, stride, offset, declaration);
}
