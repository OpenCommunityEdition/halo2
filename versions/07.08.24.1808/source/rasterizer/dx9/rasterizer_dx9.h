#ifndef __RASTERIZER_DX9_H__
#define __RASTERIZER_DX9_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/dx9/d3d9_interfaces.h"

#include <xmmintrin.h>

/* ---------- constants */

#define RASTERIZER_DX9_H "e:\\h2v\\main\\source\\rasterizer\\dx9\\rasterizer_dx9.h"

enum
{
	k_rasterizer_vertex_shader_constant_count = 256,
	k_rasterizer_pixel_shader_constant_count = 32
};

/* ---------- types */

/* What the registers of a shader hold, so that setting them to the same values again can be skipped. Its name and those of its methods are made up. */
template<unsigned long size>
class c_shader_constant_cache
{
public:
	c_shader_constant_cache()
	{
		clear();
	}

	void clear()
	{
		csmemset(m_registers, 0, sizeof(m_registers));
	}

	void set(unsigned long index, void const *data, unsigned long count)
	{
		s_register const *source= (s_register const *)data;
		s_register *destination= &m_registers[index];

		for (unsigned long i= 0; i < count; i++)
		{
			_mm_storeu_ps(destination[i].n, _mm_loadu_ps(source[i].n));
		}
	}

	bool set_if_different(unsigned long index, void const *data, unsigned long count)
	{
		match_assert(RASTERIZER_DX9_H, 73, index < size && index + count <= size);

		s_register const *source= (s_register const *)data;
		s_register *destination= &m_registers[index];

		for (unsigned long i= 0; i < count; i++)
		{
			if (unsigned long difference= (source[i].bits[0] ^ destination[i].bits[0]) | (source[i].bits[1] ^ destination[i].bits[1]) | (source[i].bits[2] ^ destination[i].bits[2]) | (source[i].bits[3] ^ destination[i].bits[3]))
			{
				set(index + i, &source[i], count - i);
				return true;
			}
		}

		return false;
	}

	float const *get_registers() const
	{
		return m_registers[0].n;
	}

private:
	union s_register
	{
		float n[4];
		unsigned long bits[4];
	};

	s_register m_registers[size];
};

/* ---------- globals */

extern IDirect3D9Ex *global_d3d_object;
extern IDirect3DDevice9 *global_d3d_device;
extern D3DCAPS9 global_d3d_caps;
extern c_shader_constant_cache<k_rasterizer_vertex_shader_constant_count> global_vertex_shader_constant_cache;
extern c_shader_constant_cache<k_rasterizer_pixel_shader_constant_count> global_pixel_shader_constant_cache;

extern IDirect3DSurface9 *global_d3d_surface_render_primary;
extern IDirect3DSurface9 *global_d3d_surface_render_z_as_target_z;
extern IDirect3DSurface9 *global_d3d_surface_render_resolved;
extern IDirect3DSurface9 *global_d3d_surface_z_as_target;

/* Drawn to in place of the back buffer when rasterizer_back_buffer_copy_enabled() says so, which it never does. Both names are made up. */
extern IDirect3DSurface9 *global_d3d_surface_back_buffer_copy;

/* 0: not drawing depth; 1: drawing it into _rasterizer_target_z; 2: drawing it into a second target together with the color. The name is made up. */
extern long g_rasterizer_z_target_mode;

/* While it is set, rasterizer_set_stencil_mode does nothing. The name is made up. */
extern bool g_rasterizer_stencil_mode_locked;

/* ---------- prototypes */

void rasterizer_shader_constants_restore(void);
bool rasterizer_back_buffer_copy_enabled(void);

/* ---------- public code */

inline void rasterizer_submit_vertex_shader_constants(unsigned long start_register, void const *data, unsigned long count, bool skip_if_same)
{
	if (!skip_if_same)
	{
		global_vertex_shader_constant_cache.set(start_register, data, count);
	}
	else if (!global_vertex_shader_constant_cache.set_if_different(start_register, data, count))
	{
		return;
	}

	global_d3d_device->SetVertexShaderConstantF(start_register, (float const *)data, count);
}

inline void rasterizer_submit_pixel_shader_constants(unsigned long start_register, void const *data, unsigned long count, bool skip_if_same)
{
	if (!skip_if_same)
	{
		global_pixel_shader_constant_cache.set(start_register, data, count);
	}
	else if (!global_pixel_shader_constant_cache.set_if_different(start_register, data, count))
	{
		return;
	}

	global_d3d_device->SetPixelShaderConstantF(start_register, (float const *)data, count);
}

#endif // __RASTERIZER_DX9_H__
