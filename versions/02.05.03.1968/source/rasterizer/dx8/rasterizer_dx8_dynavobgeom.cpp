/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "cseries/cseries_errors.h"
#include "rasterizer/dx8/rasterizer_dx8.h"
#include "rasterizer/dx8/rasterizer_dx8_errors.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_dynamic_screen_geometry.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include "rasterizer/xbox/rasterizer_xbox_targets.h"
#include "render/render.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\rasterizer\\dx8\\rasterizer_dx8_dynavobgeom.cpp"

/* ---------- public code */

void rasterizer_psuedo_dynamic_screen_quad_draw(rasterizer_dynamic_screen_geometry_parameters const *parameters, dynamic_screen_vertex *verts)
{
	bool success = true;

	match_assert(THIS_FILE, 131, global_d3d_device);

	if (rasterizer_debug_options.draw_dynamic_screen_geometry && global_window_parameters.rasterizer_target == _rasterizer_target_render_primary)
	{
		rasterizer_set_texture_bitmap_data(0, parameters->map[0], 0.0f);

		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTexture(global_d3d_device, 1, NULL));

		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MAGFILTER, parameters->point_sampled ? D3DTEXF_POINT : D3DTEXF_LINEAR));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MINFILTER, parameters->point_sampled ? D3DTEXF_POINT : D3DTEXF_LINEAR));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MIPFILTER, parameters->point_sampled ? D3DTEXF_POINT : D3DTEXF_LINEAR));

		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_CULLMODE, D3DCULL_CCW));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, true));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHATESTENABLE, false));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZENABLE, D3DZB_FALSE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, 0));

		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_COLOROP, D3DTOP_DISABLE));
		RASTERIZER_DX8_CALL(IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE));

		rasterizer_set_framebuffer_blend_function(parameters->framebuffer_blend_function);

		{
			short viewport_width = global_window_parameters.camera.viewport_bounds.x1 - global_window_parameters.camera.viewport_bounds.x0;
			short viewport_height = global_window_parameters.camera.viewport_bounds.y1 - global_window_parameters.camera.viewport_bounds.y0;
			real texture_scale_u = 1.0f;
			real texture_scale_v = 1.0f;

			if (TEST_FLAG(parameters->map[0]->flags, _bitmap_linear_bit))
			{
				texture_scale_u = 1.0f / parameters->map[0]->width;
				texture_scale_v = 1.0f / parameters->map[0]->height;
			}

			{
				real vsh_constants__screenproj[VSH_CONSTANTS__SCREENPROJ_COUNT][4] =
				{
					{ 2.0f / viewport_width, 0.0f, 0.0f, -1.0f - 1.0f / viewport_width },
					{ 0.0f, -2.0f / viewport_height, 0.0f, 1.0f + 1.0f / viewport_height },
					{ 0.0f, 0.0f, 0.0f, 0.5f },
					{ 0.0f, 0.0f, 0.0f, 1.0f },
					{ texture_scale_u * parameters->map_texture_scale[0].i, texture_scale_v * parameters->map_texture_scale[0].j, 0.0f, 1.0f }
				};

				RASTERIZER_DX8_CALL(IDirect3DDevice8_SetVertexShaderConstant(global_d3d_device, VSH_CONSTANTS__SCREENPROJ_OFFSET, vsh_constants__screenproj, VSH_CONSTANTS__SCREENPROJ_COUNT));
			}
		}

		if (success)
		{
			RASTERIZER_DX8_CALL(IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_CULLMODE, D3DCULL_CCW));

			rasterizer_set_vertex_shader(_vertex_shader_screen);

			RASTERIZER_DX8_CALL(IDirect3DDevice8_DrawPrimitiveUP(global_d3d_device, D3DPT_TRIANGLEFAN, 2, verts, sizeof(struct dynamic_screen_vertex)));
		}

		if (!success)
		{
			error(_error_silent, "### ERROR rasterizer_dynamic_screen_geometry_draw failed");
		}
	}
}
