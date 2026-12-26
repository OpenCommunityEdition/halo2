/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmaps_inlines.h"
#include "cache/geometry_cache.h"
#include "cache/texture_cache.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_system_memory.h"
#include "cseries/cseries_windows.h"
#include "cseries/debug_memory.h"
#include "cseries/profile.h"
#include "cutscene/cinematics.h"
#include "editor/editor_stubs.h"
#include "game/game_globals.h"
#include "main/main.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "rasterizer/dx9/rasterizer_dx9.h"
#include "rasterizer/dx9/rasterizer_dx9_errors.h"
#include "rasterizer/dx9/rasterizer_dx9_fullscreen_passes.h"
#include "rasterizer/dx9/rasterizer_dx9_lens_flares.h"
#include "rasterizer/dx9/rasterizer_dx9_main.h"
#include "rasterizer/dx9/rasterizer_dx9_particles.h"
#include "rasterizer/dx9/rasterizer_dx9_porn_dof.h"
#include "rasterizer/dx9/rasterizer_dx9_screen_effect.h"
#include "rasterizer/dx9/rasterizer_dx9_submit.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_cinematics.h"
#include "rasterizer/rasterizer_debug.h"
#include "rasterizer/rasterizer_dynamic_reflect.h"
#include "rasterizer/rasterizer_fog.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/rasterizer_main.h"
#include "rasterizer/rasterizer_memory.h"
#include "rasterizer/rasterizer_occlusion.h"
#include "rasterizer/rasterizer_profile.h"
#include "rasterizer/rasterizer_screen_effects.h"
#include "rasterizer/rasterizer_settings.h"
#include "rasterizer/rasterizer_stipple.h"
#include "rasterizer/rasterizer_text.h"
#include "rasterizer/rasterizer_transparent_geometry.h"
#include "rasterizer/rasterizer_vertex_definitions.h"
#include "rasterizer/xbox/rasterizer_xbox_bitmaps.h"
#include "rasterizer/xbox/rasterizer_xbox_debug.h"
#include "rasterizer/xbox/rasterizer_xbox_fog.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include "rasterizer/xbox/rasterizer_xbox_porn_dof.h"
#include "rasterizer/xbox/rasterizer_xbox_screen_effect.h"
#include "rasterizer/xbox/rasterizer_xbox_targets.h"
#include "rasterizer/xbox/rasterizer_xbox_transparent_geometry_old.h"
#include "rasterizer/xbox/rasterizer_xbox_shader_submit_new.h"
#include "rasterizer/xbox/rasterizer_xbox_vertex_shaders.h"
#include "rasterizer/xbox/rasterizer_xbox_vertex_shaders_initialize.h"
#include "render/render.h"
#include "render/render_cameras.h"
#include "render/render_layers.h"
#include "render/render_prt.h"
#include "render/render_texture_camera.h"
#include "saved_games/game_state.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "scenario/scenario_fog.h"
#include "scenario/scenario_interpolators.h"
#include "shaders/shader_definitions.h"
#include "shell/shell.h"
#include "shell/shell_xbox.h"
#include "tag_files/files.h"

#include <math.h>
#include <string.h>

#include "architect/h2alang/h2alang.h"

/* ---------- constants */

#define THIS_FILE "..\\rasterizer\\dx9\\rasterizer_dx9_main.cpp"

enum
{
	k_rasterizer_e3_hack_palette_count = 32,
	RASTERIZER_MAX_NESTED_WINDOW_DEPTH = 2,
	k_max_texture_stages = 8,
	NUMBER_OF_RASTERIZER_BUFFER_USAGES = 3
};

enum
{
	VSH_CONSTANTS__WINDOW_COUNT = 12
};

/* rasterizer_profile.cpp has no description for this one */
enum
{
	_rasterizer_profile_clear = k_rasterizer_profile_count
};

enum
{
	_rasterizer_clear_target = FLAG(_rasterizer_clear_target_bit),
	_rasterizer_clear_z = FLAG(_rasterizer_clear_z_bit),
	_rasterizer_clear_stencil = FLAG(_rasterizer_clear_stencil_bit)
};

/* Two flags of the command line that shell.h does not have. What they are called is not in the program; these names are after their effect. */
enum
{
	_shell_command_line_flag_d3d9_ex = 3,
	_shell_command_line_flag_software_vertex_processing = 4
};

/* ---------- macros */

#define RASTERIZER_DX9_CALL_NAMED(name, call) \
	do \
	{ \
		RASTERIZER_DX9_CALL_STRING(call, name); \
	} while (0)

#define BEGIN_TRACKING_NONHEAP_ALLOCATION(information) \
	do \
	{ \
		debug_begin_tracking_nonheap_allocation(information); \
	} while (0)

#define END_TRACKING_NONHEAP_ALLOCATION(information, resource, line, type, subtype, name) \
	do \
	{ \
		debug_end_tracking_nonheap_allocation(information, resource, THIS_FILE, line, type, subtype, name); \
	} while (0)

#define SYSTEM_DEBUG_MEMORY(description, line) system_debug_memory_internal(description, THIS_FILE, line)

#define SAVED_DISPLAY_SETTINGS (*(DEVMODEW *)rasterizer_globals.saved_display_settings)

/* ---------- types */

struct s_rasterizer_bloom_values
{
	real_bounds2d time_bounds;
	real_bounds2d brightness_bounds;
	real_bounds2d overbright_bounds;
};

struct s_rasterizer_bloom_globals
{
	bool in_cinematics;
	s_rasterizer_bloom_values values;
	s_rasterizer_bloom_values cinematic_values;
};

struct s_rasterizer_unlit_vertex
{
	real_point3d position;
	real_point2d texcoord;
	D3DCOLOR color;
};

/* What the file needs of the interfaces of Windows Management Instrumentation, which no header that is set up declares. */
struct IWbemClassObject : public IUnknown
{
	STDMETHOD(GetQualifierSet)(void **qualifier_set)= 0;
	STDMETHOD(Get)(LPCWSTR name, long flags, VARIANT *value, long *type, long *flavor)= 0;
};

struct IEnumWbemClassObject : public IUnknown
{
	STDMETHOD(Reset)(void)= 0;
	STDMETHOD(Next)(long timeout, ULONG count, IWbemClassObject **objects, ULONG *returned)= 0;
};

struct IWbemServices : public IUnknown
{
	STDMETHOD(unused3)(void)= 0;
	STDMETHOD(unused4)(void)= 0;
	STDMETHOD(unused5)(void)= 0;
	STDMETHOD(unused6)(void)= 0;
	STDMETHOD(unused7)(void)= 0;
	STDMETHOD(unused8)(void)= 0;
	STDMETHOD(unused9)(void)= 0;
	STDMETHOD(unused10)(void)= 0;
	STDMETHOD(unused11)(void)= 0;
	STDMETHOD(unused12)(void)= 0;
	STDMETHOD(unused13)(void)= 0;
	STDMETHOD(unused14)(void)= 0;
	STDMETHOD(unused15)(void)= 0;
	STDMETHOD(unused16)(void)= 0;
	STDMETHOD(unused17)(void)= 0;
	STDMETHOD(CreateInstanceEnum)(BSTR filter, long flags, void *context, IEnumWbemClassObject **enumerator)= 0;
};

struct IWbemLocator : public IUnknown
{
	STDMETHOD(ConnectServer)(BSTR network_resource, BSTR user, BSTR password, BSTR locale, long security_flags, BSTR authority, void *context, IWbemServices **services)= 0;
};

typedef HRESULT (WINAPI *co_set_proxy_blanket_proc)(IUnknown *proxy, DWORD authentication_service, DWORD authorization_service, OLECHAR *server_principal_name, DWORD authentication_level, DWORD impersonation_level, void *authentication_information, DWORD capabilities);

/* ---------- prototypes */

/* functions of files that have no header for them yet; the names are ours */
extern "C" extern GUID const CLSID_WbemLocator;
extern "C" extern GUID const IID_IWbemLocator;
void rasterizer_vertex_shaders_reset(void);
void rasterizer_weather_shaders_initialize(void);
void rasterizer_widgets_initialize(void);
void rasterizer_text_shaders_initialize(void);
void rasterizer_dynavobgeom_initialize(void);
void texture_cache_get_created_textures(bitmap_data ***textures, unsigned long *count);
void rasterizer_loading_wait_for_frame(void);
bool rasterizer_loading_screen_active(void);
bool rasterizer_loading_in_loading_thread(void);
void rasterizer_dynavobgeom_dispose(void);
void rasterizer_vertex_shaders_unused_dispose(void);
void rasterizer_weather_shaders_dispose(void);
void rasterizer_widgets_dispose(void);
void rasterizer_text_shaders_dispose(void);
void rasterizer_shader_submit_new_dispose(void);
long rasterizer_sun_glows_draw(long rasterizer_target);
void rasterizer_fullscreen_quad_copy_target_to_display(long rasterizer_target);

bool rasterizer_get_video_support(void);
HRESULT rasterizer_get_adapter_memory_size(long *megabytes);
static bool rasterizer_initialize_private(void);
static HWND rasterizer_window_initialize(void);
static bool rasterizer_device_initialize(rasterizer_device_parameters const *parameters, bool reset);
static int __cdecl compare_textures_by_last_use(void const *a, void const *b);
static long d3d_format_get_bits_per_pixel(D3DFORMAT format);
void rasterizer_debug_frame_usage(bool enable);
static void rasterizer_report_texture_usage(void);
static void rasterizer_preload_shaders_initialize(void);
static void rasterizer_preload_shaders_dispose(void);
static void rasterizer_preload_textures_end(void);
void rasterizer_preload_created_textures(void);
static unsigned long rasterizer_preload_textures(bitmap_data *const *textures, unsigned long texture_count, long maximum_bytes, long *running_byte_total);
void rasterizer_preload_texture_later(bitmap_data *bitmap);
static void rasterizer_preload_queued_textures(void);
void rasterizer_preload_textures_for_time(unsigned long milliseconds);
static void rasterizer_setup_window(rasterizer_window_begin_parameters const *parameters);
void rasterizer_window_get_fog(s_render_fog *fog);
void rasterizer_window_set_fog(s_render_fog const *fog);
static void rasterizer_get_bloom_values(real *brightness, real *overbright);
static void rasterizer_display_dirty_message(void);
static bool rasterizer_restore_display_settings(DWORD flags);
static bool rasterizer_dump_surface_to_bmp_file_safe(IDirect3DSurface9 *surface, char const *file_name);
static bool rasterizer_primary_targets_initialize(void);
static bool rasterizer_secondary_targets_initialize(void);
static void rasterizer_primary_targets_dispose(void);
static void rasterizer_secondary_targets_dispose(void);
void rasterizer_restore_windows_vertex_shader_constants(void);

/* ---------- globals */

static DWORD const d3d_texture_usage[NUMBER_OF_RASTERIZER_TEXTURE_USAGES]= { 0, D3DUSAGE_RENDERTARGET, D3DUSAGE_DEPTHSTENCIL };
static D3DPOOL const d3d_texture_pool[NUMBER_OF_RASTERIZER_TEXTURE_USAGES]= { D3DPOOL_MANAGED, D3DPOOL_DEFAULT, D3DPOOL_DEFAULT };
static DWORD const d3d_buffer_usage[NUMBER_OF_RASTERIZER_BUFFER_USAGES]= { D3DUSAGE_WRITEONLY, D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, D3DUSAGE_WRITEONLY };
static D3DPOOL const d3d_buffer_pool[NUMBER_OF_RASTERIZER_BUFFER_USAGES]= { D3DPOOL_MANAGED, D3DPOOL_MANAGED, D3DPOOL_MANAGED };

/* The extended device of Vista has no managed resources. */
static DWORD const d3d_ex_texture_usage[NUMBER_OF_RASTERIZER_TEXTURE_USAGES]= { 0, D3DUSAGE_RENDERTARGET, D3DUSAGE_DEPTHSTENCIL };
static D3DPOOL const d3d_ex_texture_pool[NUMBER_OF_RASTERIZER_TEXTURE_USAGES]= { D3DPOOL_DEFAULT, D3DPOOL_DEFAULT, D3DPOOL_DEFAULT };
static DWORD const d3d_ex_buffer_usage[NUMBER_OF_RASTERIZER_BUFFER_USAGES]= { D3DUSAGE_WRITEONLY, D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, D3DUSAGE_WRITEONLY };
static D3DPOOL const d3d_ex_buffer_pool[NUMBER_OF_RASTERIZER_BUFFER_USAGES]= { D3DPOOL_DEFAULT, D3DPOOL_DEFAULT, D3DPOOL_DEFAULT };

static D3DVERTEXELEMENT9 const global_d3d_vd_source[]=
{
	{ 0, 0, D3DDECLTYPE_SHORT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
	D3DDECL_END()
};
static char const global_d3d_vs_prime_source[]= "float4 main(float4 pos : POSITION) : POSITION { return pos; }";


extern HANDLE g_rasterizer_loading_thread;

static DWORD const *texture_usage_flags;
static D3DPOOL const *texture_usage_pools;
static DWORD const *buffer_usage_flags;
static D3DPOOL const *buffer_usage_pools;
bool g_rasterizer_report_shader_code;
static bool g_report_texture_usage;
bool g_rasterizer_stencil_in_use;
s_rasterizer_bloom_globals *rasterizer_bloom_globals;
IDirect3D9Ex *global_d3d_object;
IDirect3DDevice9 *global_d3d_device;
D3DCAPS9 global_d3d_caps;
long current_vertex_shader_index= NONE;
static rectangle2d dirty_message_bounds;
static byte const *dirty_message;
static long dirty_message_pixel_intensity_scale;
static short last_texture_width;
static short last_texture_height;
IDirect3DSurface9 *global_d3d_surface_screenshot;
long _cull_front;
long _cull_back;
static real window_vertex_shader_constants[4*VSH_CONSTANTS__WINDOW_COUNT];
static IDirect3DVertexDeclaration9 *global_d3d_vd_prime;
static IDirect3DVertexShader9 *global_d3d_vs_prime;
IDirect3DPixelShader9 *global_d3d_ps_white;
unsigned long *global_e3_hack_palettes[k_rasterizer_e3_hack_palette_count];

/* ---------- code */

/* Nothing calls this; what it asks is not known. */
bool rasterizer_get_video_support(void)
{
	bool supported= true;

	return supported;
}

bool rasterizer_is_windowed(void)
{
	return rasterizer_globals.display_mode == _rasterizer_display_mode_windowed;
}

DWORD rasterizer_get_window_style(long display_mode, DWORD *extended_style)
{
	if (extended_style)
	{
		*extended_style= 0;
	}

	if (display_mode == _rasterizer_display_mode_windowed)
	{
		if (shell_application_type() == _shell_application_editor)
		{
			return WS_OVERLAPPEDWINDOW;
		}
		else
		{
			return WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
		}
	}
	else if (display_mode == _rasterizer_display_mode_borderless)
	{
		if (extended_style)
		{
			*extended_style= WS_EX_TOPMOST;
		}

		return WS_POPUP;
	}
	else
	{
		return 0;
	}
}

bool rasterizer_is_initialized(void)
{
	return global_d3d_device != NULL;
}

bool rasterizer_preinitialize(void)
{
	return true;
}

/* Fits the interface, which is made for 1920 x 1200, into the size of the window. */
void rasterizer_set_resolution(long width, long height)
{
	short offset_x= 0;
	short offset_y= 0;
	short border_x= 8;
	short border_y= 8;
	real aspect_scale= 1.0f;
	real scale= 1.0f;

	offset_y= 0;
	aspect_scale= height / 1200.0f;
	offset_x= (short)((aspect_scale * 1920.0f - width) * 0.5f);
	rasterizer_globals_set_bounds(width, height, border_x, border_y, offset_x, offset_y, aspect_scale, scale);
	rasterizer_globals.display_width= (short)width;
	rasterizer_globals.display_height= (short)height;
	rasterizer_globals_unused(NONE, NONE);
	render_set_quality(rasterizer_settings_get_level_of_detail());

	long aspect_ratio= rasterizer_settings_get_screen_aspect_ratio();

	rasterizer_globals.widescreen= aspect_ratio == 1 || aspect_ratio == 2;
}

/* The memory of the video controller. Nothing calls this. */
HRESULT rasterizer_get_adapter_memory_size(long *megabytes)
{
	*megabytes= 64;

	HRESULT hr= S_OK;
	IWbemLocator *pIWbemLocator= NULL;
	IWbemServices *pIWbemServices= NULL;
	BSTR namespace_name= NULL;

	CoInitialize(NULL);
	hr= CoCreateInstance(CLSID_WbemLocator, NULL, CLSCTX_INPROC_SERVER, IID_IWbemLocator, (void **)&pIWbemLocator);

	if (SUCCEEDED(hr) && pIWbemLocator)
	{
		namespace_name= SysAllocString(L"\\\\.\\root\\cimv2");
		hr= pIWbemLocator->ConnectServer(namespace_name, NULL, NULL, NULL, 0, NULL, NULL, &pIWbemServices);

		if (SUCCEEDED(hr) && pIWbemServices)
		{
			HMODULE ole32= NULL;

			ole32= LoadLibraryW(L"ole32.dll");
			if (ole32)
			{
				co_set_proxy_blanket_proc set_proxy_blanket= NULL;

				set_proxy_blanket= (co_set_proxy_blanket_proc)GetProcAddress(ole32, "CoSetProxyBlanket");
				if (set_proxy_blanket)
				{
					set_proxy_blanket(pIWbemServices, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, 0);
				}
				FreeLibrary(ole32);
			}

			IEnumWbemClassObject *pEnumProcessorDevs= NULL;
			BSTR class_name= NULL;

			class_name= SysAllocString(L"Win32_VideoController");
			hr= pIWbemServices->CreateInstanceEnum(class_name, 0, NULL, &pEnumProcessorDevs);

			if (SUCCEEDED(hr) && pEnumProcessorDevs)
			{
				IWbemClassObject *pProcessorDev= NULL;
				DWORD uReturned= 0;
				BSTR property_name= NULL;

				pEnumProcessorDevs->Reset();
				hr= pEnumProcessorDevs->Next(5000, 1, &pProcessorDev, &uReturned);

				if (SUCCEEDED(hr) && uReturned != 0 && pProcessorDev)
				{
					VARIANT var;

					property_name= SysAllocString(L"AdapterRAM");
					hr= pProcessorDev->Get(property_name, 0, &var, NULL, NULL);
					if (SUCCEEDED(hr))
					{
						*megabytes= var.lVal;
					}
					if (property_name)
					{
						SysFreeString(property_name);
					}
				}

				if (pProcessorDev)
				{
					pProcessorDev->Release();
					pProcessorDev= NULL;
				}
			}

			if (class_name)
			{
				SysFreeString(class_name);
			}

			if (pEnumProcessorDevs)
			{
				pEnumProcessorDevs->Release();
				pEnumProcessorDevs= NULL;
			}
		}

		if (namespace_name)
		{
			SysFreeString(namespace_name);
		}

		if (pIWbemServices)
		{
			pIWbemServices->Release();
			pIWbemServices= NULL;
		}
	}

	if (pIWbemLocator)
	{
		pIWbemLocator->Release();
		pIWbemLocator= NULL;
	}

	CoUninitialize();

	return hr;
}

bool rasterizer_initialize(void)
{
	return rasterizer_initialize_private();
}

static bool rasterizer_initialize_private(void)
{
	bool success= true;
	HWND hwnd= NULL;

	if (!rasterizer_globals.initialized && shell_application_type())
	{
		{
			OSVERSIONINFOW os_version;

			os_version.dwOSVersionInfoSize= sizeof(os_version);
			if (GetVersionExW(&os_version))
			{
				if (os_version.dwMajorVersion >= 6)
				{
					rasterizer_globals.use_d3d9_ex= true;
				}
				else
				{
					error(_error_silent, "### ERROR this machine isn't vista!");
					main_exit_game();
					success= false;
				}
			}
		}

		if (success)
		{
			HMODULE d3d9= LoadLibraryW(L"d3d9");

			if (d3d9)
			{
				*(FARPROC *)&rasterizer_globals.Direct3DCreate9Ex= GetProcAddress(d3d9, "Direct3DCreate9Ex");
				if (rasterizer_globals.Direct3DCreate9Ex)
				{
				}
				else
				{
					error(_error_silent, "### ERROR failed to obtain Direct3DCreate9Ex function pointer");
					main_exit_game();
					success= false;
				}
			}
			else
			{
				error(_error_silent, "### ERROR failed to dynamically load d3d9.dll");
				main_exit_game();
				success= false;
			}
		}

		if (!shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_d3d9_ex))
		{
			rasterizer_globals.use_d3d9_ex= false;
		}

		if (success)
		{
			if (rasterizer_globals.use_d3d9_ex)
			{
				match_assert(THIS_FILE, 964, rasterizer_globals.Direct3DCreate9Ex);
				if (FAILED(rasterizer_globals.Direct3DCreate9Ex(D3D9_SDK_VERSION, &global_d3d_object)))
				{
					error(_error_silent, "### ERROR failed to create D3D object with the Ex version of D3D");
					main_exit_game();
					success= false;
				}
			}
			else
			{
				global_d3d_object= (IDirect3D9Ex *)Direct3DCreate9(D3D9_SDK_VERSION);
			}

			if (!global_d3d_object)
			{
				error(_error_log, "### ERROR failed to create D3D object");
				success= false;
			}
		}

		if (success)
		{
			if (rasterizer_globals.use_d3d9_ex)
			{
				texture_usage_flags= d3d_ex_texture_usage;
				texture_usage_pools= d3d_ex_texture_pool;
				buffer_usage_flags= d3d_ex_buffer_usage;
				buffer_usage_pools= d3d_ex_buffer_pool;
			}
			else
			{
				texture_usage_flags= d3d_texture_usage;
				texture_usage_pools= d3d_texture_pool;
				buffer_usage_flags= d3d_buffer_usage;
				buffer_usage_pools= d3d_buffer_pool;
			}

			if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_software_vertex_processing))
			{
				g_system_capabilities.hardware_vertex_processing= false;
			}
		}

		if (success)
		{
			rasterizer_globals_initialize();
			rasterizer_settings_initialize(false);

			if (game_in_editor())
			{
				rasterizer_globals.display_mode= _rasterizer_display_mode_windowed;
			}
			if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_windowed))
			{
				rasterizer_globals.display_mode= _rasterizer_display_mode_windowed;

				long mode= _rasterizer_display_mode_windowed;

				rasterizer_settings_set_display_mode(&mode);
			}
			if (rasterizer_globals.display_mode == _rasterizer_display_mode_fullscreen)
			{
				rasterizer_globals.display_mode= _rasterizer_display_mode_borderless;
			}

			hwnd= rasterizer_window_initialize();
			success= hwnd != NULL;
		}

		success= success && rasterizer_device_initialize((rasterizer_device_parameters const *)&rasterizer_debug_options, false);
		if (success)
		{
			rasterizer_shader_submit_initialize();
			rasterizer_shader_submit_reset();
			rasterizer_stipple_initialize();
			rasterizer_submit_initialize();
			rasterizer_dynavobgeom_initialize();
			rasterizer_screen_effect_initialize();
			rasterizer_text_shaders_initialize();
			rasterizer_widgets_initialize();
			rasterizer_porn_dof_initialize();
			rasterizer_vertex_shaders_reset();
			rasterizer_weather_shaders_initialize();
			csmemset(global_e3_hack_palettes, 0, sizeof(global_e3_hack_palettes));
			rasterizer_submit_renderstate(D3DRS_ZENABLE, D3DZB_TRUE);
			rasterizer_submit_renderstate(D3DRS_ZWRITEENABLE, TRUE);
			rasterizer_submit_renderstate(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
			rasterizer_submit_renderstate(D3DRS_DEPTHBIAS, 0);
			rasterizer_submit_renderstate(D3DRS_ALPHATESTENABLE, FALSE);
			rasterizer_submit_renderstate(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
			rasterizer_submit_renderstate(D3DRS_ALPHAREF, 0);
			rasterizer_submit_renderstate(D3DRS_ALPHABLENDENABLE, FALSE);
			rasterizer_submit_renderstate(D3DRS_SRCBLEND, D3DBLEND_ONE);
			rasterizer_submit_renderstate(D3DRS_DESTBLEND, D3DBLEND_ZERO);
			rasterizer_submit_renderstate(D3DRS_BLENDOP, D3DBLENDOP_ADD);
			rasterizer_submit_renderstate(D3DRS_FOGENABLE, TRUE);
			rasterizer_submit_renderstate(D3DRS_LIGHTING, FALSE);
			rasterizer_submit_renderstate(D3DRS_SPECULARENABLE, TRUE);
		}

		if (success)
		{
			rasterizer_memory_initialize();
			SYSTEM_DEBUG_MEMORY("after rasterizer_memory_initialize()", 1119);
		}

		success= success && rasterizer_primary_targets_initialize();
		success= success && rasterizer_particles_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_primary_targets_initialize()", 1125);
		success= success && rasterizer_secondary_targets_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_secondary_targets_initialize()", 1129);
		success= success && rasterizer_targets_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_targets_initialize()", 1133);
		success= success && rasterizer_default_bitmaps_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_default_bitmaps_initialize()", 1137);
		success= success && rasterizer_transparent_geometry_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_transparent_geometry_initialize()", 1141);
		success= success && rasterizer_vertex_shaders_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_vertex_shaders_initialize()", 1145);
		success= success && rasterizer_debug_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_debug_initialize()", 1149);
		success= success && rasterizer_text_cache_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_text_cache_initialize()", 1156);
		success= success && rasterizer_profile_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_profile_initialize()", 1163);
		success= success && rasterizer_dynamic_reflect_initialize();
		SYSTEM_DEBUG_MEMORY("after rasterizer_dynamic_reflect_initialize()", 1167);

		if (success)
		{
			rasterizer_preload_shaders_initialize();
		}

		if (success)
		{
			rasterizer_cinematics_initialize();
			SYSTEM_DEBUG_MEMORY("after rasterizer_cinematics_initialize()", 1182);
			geometry_cache_new();
			SYSTEM_DEBUG_MEMORY("after geometry_cache_new()", 1185);
			texture_cache_new();
			SYSTEM_DEBUG_MEMORY("after texture_cache_new()", 1188);
			rasterizer_occlusion_initialize();
			SYSTEM_DEBUG_MEMORY("after rasterizer_occlusion_initialize()", 1191);
			rasterizer_bloom_globals= (s_rasterizer_bloom_globals *)game_state_malloc("rasterizer bloom globals", NULL, sizeof(s_rasterizer_bloom_globals));
			rasterizer_bloom_override_globals_initialize();
		}

		rasterizer_globals.texture_preload_queue.first_index= 0;
		rasterizer_globals.texture_preload_queue.count= 0;

		if (success)
		{
			rasterizer_globals.initialized= true;
		}
		else
		{
			error(_error_log, "### ERROR failed to initialize rasterizer");
		}
	}

	return success;
}

static HWND rasterizer_window_initialize(void)
{
	bool success= true;

	if (!window_globals.hWnd)
	{
		short width= rasterizer_globals.screen_bounds.x1 - rasterizer_globals.screen_bounds.x0;
		short height= rasterizer_globals.screen_bounds.y1 - rasterizer_globals.screen_bounds.y0;
		HWND hwnd;
		WNDCLASSEXW window_class;
		HICON icon= LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(101));

		if (!icon)
		{
			icon= LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION);
		}

		csmemset(&window_class, 0, sizeof(window_class));
		window_class.cbSize= sizeof(window_class);
		window_class.style= CS_CLASSDC | CS_HREDRAW | CS_VREDRAW;
		window_class.lpfnWndProc= (WNDPROC)window_globals.MainWndProc;
		window_class.cbClsExtra= 0;
		window_class.cbWndExtra= 0;
		window_class.hInstance= window_globals.hInstance;
		window_class.hIcon= icon;
		window_class.hCursor= LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
		window_class.hbrBackground= NULL;
		window_class.lpszMenuName= NULL;
		window_class.lpszClassName= c_string_converter(window_globals.class_name).get_wide();
		window_class.hIconSm= NULL;

		if (success)
		{
			success= RegisterClassExW(&window_class)>0;
		}

		if (success)
		{
			rasterizer_globals.display_settings_changed= false;
			csmemset(&SAVED_DISPLAY_SETTINGS, 0, sizeof(SAVED_DISPLAY_SETTINGS));
			SAVED_DISPLAY_SETTINGS.dmSize= sizeof(SAVED_DISPLAY_SETTINGS);
			SAVED_DISPLAY_SETTINGS.dmDriverExtra= 0;
			SAVED_DISPLAY_SETTINGS.dmFields= DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
			rasterizer_globals.saved_display_settings_valid= EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &SAVED_DISPLAY_SETTINGS) != 0;

			if (rasterizer_globals.display_mode == _rasterizer_display_mode_borderless)
			{
				DEVMODEW dev_mode;
				LONG result;

				rasterizer_globals.display_settings_changed= true;
				csmemset(&dev_mode, 0, sizeof(dev_mode));
				dev_mode.dmSize= sizeof(dev_mode);
				dev_mode.dmDriverExtra= 0;
				dev_mode.dmBitsPerPel= 32;
				dev_mode.dmPelsWidth= width;
				dev_mode.dmPelsHeight= height;
				dev_mode.dmDisplayFrequency= rasterizer_settings_get_refresh_rate();
				dev_mode.dmFields= DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
				result= ChangeDisplaySettingsW(&dev_mode, 0);
				if (result != DISP_CHANGE_SUCCESSFUL)
				{
					error(_error_silent, "ChangeDisplaySettings failed: 0x%8x", result);
					rasterizer_globals.display_mode= _rasterizer_display_mode_windowed;
				}
			}
			else
			{
				rasterizer_restore_display_settings(0);
			}

			DWORD extended_style= 0;
			DWORD style= rasterizer_get_window_style(rasterizer_globals.display_mode, &extended_style);

			hwnd= CreateWindowExW(0, c_string_converter(window_globals.class_name).get_wide(), c_string_converter(window_globals.window_title).get_wide(), style, 0, 0, width, height, GetDesktopWindow(), NULL, window_class.hInstance, NULL);
			if (!hwnd)
			{
				success= false;
			}
			window_globals.hWnd= hwnd;
		}

		if (success)
		{
			RECT client_rect;
			RECT window_rect;
			long client_width;
			long client_height;
			long window_width;
			long window_height;

			shell_application_type();
			GetClientRect(hwnd, &client_rect);
			GetWindowRect(hwnd, &window_rect);
			client_width= client_rect.right - client_rect.left;
			client_height= client_rect.bottom - client_rect.top;
			window_width= window_rect.right - window_rect.left;
			window_height= window_rect.bottom - window_rect.top;
			success= SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, width + window_width - client_width, height + window_height - client_height, SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_NOREDRAW | SWP_NOMOVE)>0;
		}

		if (success)
		{
			ShowWindow(hwnd, window_globals.nCmdShow);
			SetForegroundWindow(window_globals.hWnd);
			SetFocus(window_globals.hWnd);
		}
		else
		{
			LPWSTR lpMsgBuf;

			FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&lpMsgBuf, 0, NULL);
			MessageBoxW(NULL, lpMsgBuf, c_string_resource(0x13BA).c_str(), MB_OK | MB_ICONINFORMATION);
			LocalFree(lpMsgBuf);
			error(_error_silent, c_string_resource(0x13BA).c_str());
		}
	}

	return success ? window_globals.hWnd : NULL;
}

UINT rasterizer_get_adapter(void)
{
	UINT adapter_index= D3DADAPTER_DEFAULT;

	if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_monitor))
	{
		UINT requested_adapter_index= shell_command_line_flag_get((e_shell_command_line_flag)_shell_command_line_flag_monitor);
		UINT adapter_count= global_d3d_object->GetAdapterCount();

		if (requested_adapter_index < adapter_count)
		{
			adapter_index= requested_adapter_index;
		}
	}

	return adapter_index;
}

static bool rasterizer_device_initialize(rasterizer_device_parameters const *parameters, bool reset)
{
	D3DPRESENT_PARAMETERS9 d3d_present_parameters;
	UINT adapter_index= rasterizer_get_adapter();
	bool success= true;

	match_assert(THIS_FILE, 1393, parameters);

	csmemmove(&rasterizer_globals.device_parameters, parameters, sizeof(rasterizer_globals.device_parameters));
	csmemset(&d3d_present_parameters, 0, sizeof(d3d_present_parameters));
	d3d_present_parameters.Flags= 0;
	d3d_present_parameters.hDeviceWindow= window_globals.hWnd;
	if (rasterizer_globals.display_mode != _rasterizer_display_mode_fullscreen)
	{
		d3d_present_parameters.Windowed= TRUE;
	}
	else
	{
		d3d_present_parameters.Windowed= FALSE;
	}
	rasterizer_globals.back_buffer_format= D3DFMT_A8R8G8B8;
	d3d_present_parameters.EnableAutoDepthStencil= FALSE;
	d3d_present_parameters.AutoDepthStencilFormat= (D3DFORMAT)rasterizer_globals.depth_stencil_format;
	d3d_present_parameters.BackBufferFormat= (D3DFORMAT)rasterizer_globals.back_buffer_format;
	d3d_present_parameters.BackBufferWidth= rasterizer_globals.screen_bounds.x1 - rasterizer_globals.screen_bounds.x0;
	d3d_present_parameters.BackBufferHeight= rasterizer_globals.screen_bounds.y1 - rasterizer_globals.screen_bounds.y0;
	d3d_present_parameters.MultiSampleType= D3DMULTISAMPLE_NONE;
	d3d_present_parameters.MultiSampleQuality= 0;
	d3d_present_parameters.SwapEffect= D3DSWAPEFFECT_DISCARD;
	if (rasterizer_globals.display_mode == _rasterizer_display_mode_fullscreen)
	{
		d3d_present_parameters.FullScreen_RefreshRateInHz= rasterizer_globals.refresh_rate;
	}
	if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_no_vsync) || g_low_quality_bitmaps || !g_system_capabilities.unknown18)
	{
		d3d_present_parameters.PresentationInterval= D3DPRESENT_INTERVAL_IMMEDIATE;
	}
	else
	{
		d3d_present_parameters.PresentationInterval= D3DPRESENT_INTERVAL_ONE;
	}

	if (!global_d3d_device)
	{
		s_system_memory_information memory_information;

		BEGIN_TRACKING_NONHEAP_ALLOCATION(&memory_information);

		if (rasterizer_globals.use_d3d9_ex)
		{
			D3DDISPLAYMODEEX *fs_disp_mode;
			D3DDISPLAYMODEEX fdmode;
			UINT scan_line_ordering= 1; /* progressive */
			IDirect3DDevice9Ex *temp_d3d_device= NULL;

			fs_disp_mode= &fdmode;
			fs_disp_mode->Format= (D3DFORMAT)rasterizer_globals.back_buffer_format;
			fs_disp_mode->Height= d3d_present_parameters.BackBufferHeight;
			fs_disp_mode->Width= d3d_present_parameters.BackBufferWidth;
			fs_disp_mode->RefreshRate= d3d_present_parameters.FullScreen_RefreshRateInHz;
			fs_disp_mode->Size= sizeof(D3DDISPLAYMODEEX);
			fs_disp_mode->ScanLineOrdering= scan_line_ordering;

			if (rasterizer_globals.display_mode == _rasterizer_display_mode_fullscreen)
			{
				RASTERIZER_DX9_CALL_NAMED("CreateDeviceEx", global_d3d_object->CreateDeviceEx(adapter_index, D3DDEVTYPE_HAL, window_globals.hWnd, (g_system_capabilities.hardware_vertex_processing ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_MULTITHREADED | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_FPU_PRESERVE, &d3d_present_parameters, fs_disp_mode, &temp_d3d_device));
			}
			else
			{
				RASTERIZER_DX9_CALL_NAMED("CreateDeviceEx", global_d3d_object->CreateDeviceEx(adapter_index, D3DDEVTYPE_HAL, window_globals.hWnd, (g_system_capabilities.hardware_vertex_processing ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_MULTITHREADED | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_FPU_PRESERVE, &d3d_present_parameters, NULL, &temp_d3d_device));
			}
			global_d3d_device= temp_d3d_device;
		}
		else
		{
			RASTERIZER_DX9_CALL_NAMED("CreateDevice", global_d3d_object->CreateDevice(adapter_index, D3DDEVTYPE_HAL, window_globals.hWnd, (g_system_capabilities.hardware_vertex_processing ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_MULTITHREADED | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_FPU_PRESERVE, &d3d_present_parameters, &global_d3d_device));
		}

		END_TRACKING_NONHEAP_ALLOCATION(&memory_information, global_d3d_device, 1542, "d3d", "global d3d device", NULL);
	}
	else if (rasterizer_globals.use_d3d9_ex)
	{
		if (rasterizer_globals.display_mode == _rasterizer_display_mode_fullscreen)
		{
			D3DDISPLAYMODEEX *fs_disp_mode;
			D3DDISPLAYMODEEX fdmode;
			UINT scan_line_ordering= 1; /* progressive */

			fs_disp_mode= &fdmode;
			fs_disp_mode->Format= (D3DFORMAT)rasterizer_globals.back_buffer_format;
			fs_disp_mode->Height= d3d_present_parameters.BackBufferHeight;
			fs_disp_mode->Width= d3d_present_parameters.BackBufferWidth;
			fs_disp_mode->RefreshRate= d3d_present_parameters.FullScreen_RefreshRateInHz;
			fs_disp_mode->Size= sizeof(D3DDISPLAYMODEEX);
			fs_disp_mode->ScanLineOrdering= scan_line_ordering;
			RASTERIZER_DX9_CALL(((IDirect3DDevice9Ex *)global_d3d_device)->ResetEx(&d3d_present_parameters,fs_disp_mode));
		}
		else
		{
			RASTERIZER_DX9_CALL(((IDirect3DDevice9Ex *)global_d3d_device)->ResetEx(&d3d_present_parameters,NULL));
		}
	}
	else
	{
		RASTERIZER_DX9_CALL(global_d3d_device->Reset(&d3d_present_parameters));
	}

	if (!global_d3d_device)
	{
		success= false;
	}

	SYSTEM_DEBUG_MEMORY("after CreateDevice/ResetDevice", 1662);

	if (success)
	{
		RASTERIZER_DX9_CALL(global_d3d_device->GetDeviceCaps(&global_d3d_caps));
	}

	if (!success)
	{
		error(_error_log, "### ERROR rasterizer_device_initialize() failed");
	}

	rasterizer_globals.unknownE1= false;

	return success;
}

/* The most recently used first. */
static int __cdecl compare_textures_by_last_use(void const *a, void const *b)
{
	bitmap_data const *bitmap_a= *(bitmap_data const *const *)a;
	bitmap_data const *bitmap_b= *(bitmap_data const *const *)b;

	if (!bitmap_a)
	{
		return 1;
	}

	if (!bitmap_b)
	{
		return -1;
	}

	return (int)((long)bitmap_b->frame_indices.last_used - bitmap_a->frame_indices.last_used);
}

static long d3d_format_get_bits_per_pixel(D3DFORMAT format)
{
	switch ((long)format)
	{
	case D3DFMT_A8:
	case D3DFMT_P8:
	case D3DFMT_L8:
		return 8;
	case D3DFMT_R5G6B5:
	case D3DFMT_A1R5G5B5:
	case D3DFMT_A4R4G4B4:
	case D3DFMT_A8L8:
	case D3DFMT_V8U8:
	case D3DFMT_R16F:
		return 16;
	case D3DFMT_A8R8G8B8:
	case D3DFMT_X8R8G8B8:
	case D3DFMT_G16R16:
	case D3DFMT_G16R16F:
	case D3DFMT_R32F:
		return 32;
	case D3DFMT_DXT1:
		return 4;
	case D3DFMT_DXT3:
	case D3DFMT_DXT5:
		return 8;
	case D3DFMT_A16B16G16R16F:
	case D3DFMT_G32R32F:
		return 64;
	case D3DFMT_A32B32G32R32F:
		return 128;
	default:
		return 32;
	}
}

void rasterizer_debug_frame_usage(bool enable)
{
	g_report_texture_usage= enable;
}

static void rasterizer_report_texture_usage(void)
{
	if (!g_report_texture_usage)
	{
		return;
	}

	bitmap_data **created_textures;
	unsigned long created_texture_count;
	long byte_total= 0;
	long texture_2d_count= 0;
	long texture_3d_count= 0;
	long texture_cube_count= 0;

	texture_cache_get_created_textures(&created_textures, &created_texture_count);

	for (unsigned long texture_index= 0; texture_index < created_texture_count; texture_index++)
	{
		if (!created_textures[texture_index] || !created_textures[texture_index]->hardware_format || created_textures[texture_index]->frame_indices.last_used != rasterizer_globals.frame_index)
		{
			continue;
		}

		IDirect3DBaseTexture9 *texture= (IDirect3DBaseTexture9 *)created_textures[texture_index]->hardware_format;
		long texture_bytes= 0;
		DWORD level_count= texture->GetLevelCount();
		DWORD level;

		switch (created_textures[texture_index]->type)
		{
		case _bitmap_type_2d:
			for (level= 0; level < level_count; level++)
			{
				D3DSURFACE_DESC9 theDesc;

				((IDirect3DTexture9 *)texture)->GetLevelDesc(level, &theDesc);
				texture_bytes+= theDesc.Width * theDesc.Height * d3d_format_get_bits_per_pixel(theDesc.Format) / 8;
			}
			texture_2d_count++;
			break;
		case _bitmap_type_3d:
			for (level= 0; level < level_count; level++)
			{
				D3DVOLUME_DESC9 theDesc;

				((IDirect3DVolumeTexture9 *)texture)->GetLevelDesc(level, &theDesc);
				texture_bytes+= theDesc.Width * theDesc.Height * theDesc.Depth * d3d_format_get_bits_per_pixel(theDesc.Format) / 8;
			}
			texture_3d_count++;
			break;
		case _bitmap_type_cube_map:
			for (level= 0; level < level_count; level++)
			{
				D3DSURFACE_DESC9 theDesc;

				((IDirect3DCubeTexture9 *)texture)->GetLevelDesc(level, &theDesc);
				texture_bytes+= theDesc.Width * 6 * theDesc.Height * d3d_format_get_bits_per_pixel(theDesc.Format) / 8;
			}
			texture_cube_count++;
			break;
		}

		byte_total+= texture_bytes;
	}

	error(_error_silent, "Frame %llu texture usage: %i 2d, %i 3d, %i cube, %i bytetotal", rasterizer_globals.frame_index, texture_2d_count, texture_3d_count, texture_cube_count, byte_total);
}

/* The driver compiles a shader when it is used for the first time: these two are for that. */
static void rasterizer_preload_shaders_initialize(void)
{
	bool success= true;
	ID3DXBuffer *pShader= NULL;

	RASTERIZER_DX9_CALL(global_d3d_device->CreateVertexDeclaration(global_d3d_vd_source, &global_d3d_vd_prime));
	RASTERIZER_DX9_CALL(D3DXCompileShader(global_d3d_vs_prime_source, strlen(global_d3d_vs_prime_source), NULL, NULL, "main", "vs_2_0", 0, &pShader, NULL, NULL));
	RASTERIZER_DX9_CALL(global_d3d_device->CreateVertexShader((DWORD*)pShader->GetBufferPointer(), &global_d3d_vs_prime));

	if (pShader)
	{
		pShader->Release();
	}
}

static void rasterizer_preload_shaders_dispose(void)
{
	if (global_d3d_vd_prime)
	{
		global_d3d_vd_prime->Release();
		global_d3d_vd_prime= NULL;
	}

	if (global_d3d_vs_prime)
	{
		global_d3d_vs_prime->Release();
		global_d3d_vs_prime= NULL;
	}
}

static void rasterizer_preload_textures_end(void)
{
}

template<typename t_type>
inline t_type &pass_through(t_type &value)
{
	return value;
}

/* Draws the textures that exist, the most recently used first, until they fill 80 % of the video memory. */
void rasterizer_preload_created_textures(void)
{
	if (!global_rasterizer_data)
	{
		return;
	}

	bitmap_data **created_textures;
	unsigned long created_texture_count;
	unsigned long start_ms;
	long running_byte_total;
	long maximum_bytes;
	unsigned long texture_count;

	texture_cache_get_created_textures(&created_textures, &created_texture_count);
	start_ms= system_milliseconds();
	pass_through(start_ms);
	qsort(created_textures, created_texture_count, sizeof(created_textures[0]), compare_textures_by_last_use);
	running_byte_total= 0;
	maximum_bytes= (long)(g_system_capabilities.video_memory_size * 0.8);
	texture_count= rasterizer_preload_textures(created_textures, created_texture_count, maximum_bytes, &running_byte_total);
	rasterizer_preload_textures_end();
	rasterizer_submit_render_target(global_d3d_surface_sun_glow_primary, NULL, false);
	global_d3d_device->Clear(0, NULL, D3DCLEAR_TARGET, 0, 0.0f, 0);
	error(_error_silent, "%i:%i %i:%i %i(ms)\n", texture_count, created_texture_count, running_byte_total, maximum_bytes, system_milliseconds() - start_ms);
}

/* Draws a tiny quad with each texture, so that the driver takes it to video memory. Returns how many it has looked at; no limit if maximum_bytes is negative. */
static unsigned long rasterizer_preload_textures(
	bitmap_data *const *textures,
	unsigned long texture_count,
	long maximum_bytes,
	long *running_byte_total)
{
	D3DVIEWPORT8 teensy_viewport;
	s_rasterizer_unlit_vertex vertices[4];

	teensy_viewport.X= 0;
	teensy_viewport.Y= 0;
	teensy_viewport.Height= 16;
	teensy_viewport.Width= 16;
	teensy_viewport.MaxZ= 1.0f;
	teensy_viewport.MinZ= 0.0f;

	rasterizer_submit_renderstate(D3DRS_CULLMODE, D3DCULL_NONE);
	rasterizer_submit_renderstate(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
	rasterizer_submit_renderstate(D3DRS_ALPHABLENDENABLE, FALSE);
	rasterizer_globals.unknownD5= true;
	rasterizer_submit_sampler_state(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	rasterizer_submit_sampler_state(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	rasterizer_submit_sampler_state(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	rasterizer_submit_sampler_state(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	rasterizer_submit_sampler_state(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
	rasterizer_submit_sampler_state(0, D3DSAMP_MAXANISOTROPY, 1);
	rasterizer_submit_sampler_state(0, D3DSAMP_MIPMAPLODBIAS, 0);
	rasterizer_submit_sampler_state(0, D3DSAMP_MAXMIPLEVEL, 0);
	rasterizer_set_stencil_mode(_rasterizer_stencil_mode_none);

	vertices[0].color= vertices[1].color= vertices[2].color= vertices[3].color= 0xFFFFFFFF;
	vertices[0].texcoord.x= 0.0f;
	vertices[0].texcoord.y= 0.0f;
	vertices[0].position.x= -1.0f;
	vertices[0].position.y= 1.0f;
	vertices[0].position.z= 0.0f;
	vertices[1].texcoord.x= 0.0f;
	vertices[1].texcoord.y= 1.0f;
	vertices[1].position.x= -1.0f;
	vertices[1].position.y= -1.0f;
	vertices[1].position.z= 0.0f;
	vertices[2].texcoord.x= 1.0f;
	vertices[2].texcoord.y= 1.0f;
	vertices[2].position.x= 1.0f;
	vertices[2].position.y= -1.0f;
	vertices[2].position.z= 0.0f;
	vertices[3].texcoord.x= 1.0f;
	vertices[3].texcoord.y= 0.0f;
	vertices[3].position.x= 1.0f;
	vertices[3].position.y= 1.0f;
	vertices[3].position.z= 0.0f;

	long byte_total= 0;

	rasterizer_set_vertex_shader(10);
	global_d3d_device->SetPixelShader(lens_flare_pixel_shaders[_shader_sun_texture]);
	rasterizer_submit_vertex_declaration(_rasterizer_vertex_declaration_dynamic_unlit);
	rasterizer_submit_stream_and_declaration_flush();
	rasterizer_submit_render_target(global_d3d_surface_sun_glow_primary, NULL, false);

	match_assert(THIS_FILE, 1871, !rasterizer_loading_screen_active() || rasterizer_loading_in_loading_thread());
	global_d3d_device->BeginScene();

	for (unsigned long texture_index= 0; texture_index < texture_count && (byte_total < (unsigned long)maximum_bytes || maximum_bytes < 0); texture_index++)
	{
		if (!textures[texture_index] || !textures[texture_index]->hardware_format)
		{
			continue;
		}

		IDirect3DBaseTexture9 *texture= (IDirect3DBaseTexture9 *)textures[texture_index]->hardware_format;
		long texture_bytes= 0;
		DWORD level_count= texture->GetLevelCount();
		DWORD level;

		switch (textures[texture_index]->type)
		{
		case _bitmap_type_2d:
			for (level= 0; level < level_count; level++)
			{
				D3DSURFACE_DESC9 theDesc;

				((IDirect3DTexture9 *)texture)->GetLevelDesc(level, &theDesc);
				texture_bytes+= theDesc.Width * theDesc.Height * d3d_format_get_bits_per_pixel(theDesc.Format) / 8;
			}
			break;
		case _bitmap_type_3d:
			continue;
			break;
		case _bitmap_type_cube_map:
			for (level= 0; level < level_count; level++)
			{
				D3DSURFACE_DESC9 theDesc;

				((IDirect3DCubeTexture9 *)texture)->GetLevelDesc(level, &theDesc);
				texture_bytes+= theDesc.Width * 6 * theDesc.Height * d3d_format_get_bits_per_pixel(theDesc.Format) / 8;
			}
			break;
		}

		rasterizer_submit_texture(0, texture);
		rasterizer_submit_primitive_up(D3DPT_TRIANGLEFAN, 2, vertices, sizeof(vertices[0]));
		byte_total+= texture_bytes;
	}

	rasterizer_synchronize_textures();
	if (running_byte_total)
	{
		*running_byte_total= byte_total;
	}
	global_d3d_device->EndScene();
	rasterizer_globals.unknownD5= false;

	return texture_index;
}

void rasterizer_preload_texture_later(bitmap_data *bitmap)
{
	if (rasterizer_globals.texture_preload_queue.count < NUMBEROF(rasterizer_globals.texture_preload_queue.bitmaps) && bitmap->type != _bitmap_type_3d)
	{
		long queue_index= rasterizer_globals.texture_preload_queue.first_index;
		bool queued= false;

		for (long i= 0; i < rasterizer_globals.texture_preload_queue.count; i++)
		{
			if (rasterizer_globals.texture_preload_queue.bitmaps[queue_index] == bitmap)
			{
				queued= true;
				break;
			}

			queue_index++;
			if (queue_index == NUMBEROF(rasterizer_globals.texture_preload_queue.bitmaps))
			{
				queue_index= 0;
			}
		}

		if (!queued)
		{
			rasterizer_globals.texture_preload_queue.count++;
			rasterizer_globals.texture_preload_queue.bitmaps[queue_index]= bitmap;
		}
	}
}

/* Ten in one frame. */
static void rasterizer_preload_queued_textures(void)
{
	if (global_rasterizer_data && rasterizer_globals.texture_preload_queue.count > 0)
	{
		long texture_count= MIN(10, MIN(rasterizer_globals.texture_preload_queue.count, NUMBEROF(rasterizer_globals.texture_preload_queue.bitmaps) - rasterizer_globals.texture_preload_queue.first_index));

		rasterizer_preload_textures(&rasterizer_globals.texture_preload_queue.bitmaps[rasterizer_globals.texture_preload_queue.first_index], texture_count, NONE, NULL);
		rasterizer_globals.texture_preload_queue.first_index+= texture_count;
		rasterizer_globals.texture_preload_queue.count-= texture_count;
		if (rasterizer_globals.texture_preload_queue.first_index >= NUMBEROF(rasterizer_globals.texture_preload_queue.bitmaps))
		{
			rasterizer_globals.texture_preload_queue.first_index= 0;
		}
	}
}

void rasterizer_preload_textures_for_time(unsigned long milliseconds)
{
	match_assert(THIS_FILE, 2090, rasterizer_loading_in_loading_thread());

	DWORD end_time= GetTickCount() + milliseconds;
	DWORD time;

	do
	{
		rasterizer_preload_queued_textures();
		time= GetTickCount();
	} while (time < end_time);

	if (time < end_time)
	{
		Sleep(end_time - time);
	}
}

bool rasterizer_recreate_device(bool reset)
{
	bool success= true;

	if (rasterizer_globals.device_lost)
	{
		if (g_rasterizer_loading_thread)
		{
			rasterizer_loading_wait_for_frame();
			WaitForSingleObject(g_rasterizer_loading_thread, INFINITE);
		}

		rasterizer_primary_targets_dispose();
		rasterizer_secondary_targets_dispose();
		rasterizer_targets_dispose();
		rasterizer_occlusion_dispose_from_old_map();
		rasterizer_particles_dispose();
		success= rasterizer_device_initialize(&rasterizer_globals.device_parameters, reset);
		if (success)
		{
			success= success && rasterizer_particles_initialize();
			success= success && rasterizer_primary_targets_initialize();
			success= success && rasterizer_secondary_targets_initialize();
			success= success && rasterizer_targets_initialize();
			if (success)
			{
				rasterizer_occlusion_initialize_for_new_map();
				rasterizer_globals.device_lost= false;
				rasterizer_shader_submit_initialize();
				success= !rasterizer_globals.device_lost;
			}
		}
	}

	return success;
}

void rasterizer_reset_state(void)
{
	if (!rasterizer_text_cache_is_initialized())
	{
		rasterizer_text_cache_initialize();
	}

	rasterizer_globals_initialize();
	rasterizer_profile_reset_state();
	rasterizer_transparent_geometry_reset();
	rasterizer_set_target(_rasterizer_target_render_primary, 0, true);
	g_rasterizer_window_stack_top= NONE;
}

void rasterizer_frame_begin(rasterizer_frame_begin_parameters const *parameters)
{
	bool success= true;

	match_assert(THIS_FILE, 2190, global_d3d_device);
	match_assert(THIS_FILE, 2192, parameters);
	match_assert(THIS_FILE, 2193, parameters->frame_type>_render_frame_none && parameters->frame_type<NUMBER_OF_RENDER_FRAME_TYPES);
	match_assert(THIS_FILE, 2194, parameters->time>=0.0f);
	global_frame_parameters= *parameters;
	rasterizer_globals.z_near_value= rasterizer_distance_to_z_value(rasterizer_globals.clip_planes.z_near, _rasterizer_z_value_z_buffer);
	rasterizer_globals.z_far_value= rasterizer_distance_to_z_value(rasterizer_globals.clip_planes.z_far, _rasterizer_z_value_z_buffer);
	if (rasterizer_globals.clip_planes.z_near == 0.0f)
	{
		rasterizer_globals.clip_planes.z_near= rasterizer_clip_defaults.z_near;
	}
	if (rasterizer_globals.clip_planes.z_far == 0.0f)
	{
		rasterizer_globals.clip_planes.z_far= rasterizer_clip_defaults.z_far;
	}
	rasterizer_globals.clip_planes.z_near= rasterizer_get_near_clip_distance();
	rasterizer_globals.clip_planes.z_far= rasterizer_get_far_clip_distance();
	rasterizer_profile_frame_begin();
	rasterizer_occlusion_frame_begin();
	match_assert(THIS_FILE, 2226, !rasterizer_loading_screen_active());
	RASTERIZER_DX9_CALL(global_d3d_device->BeginScene());
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_frame_begin failed");
	}

	if (global_d3d_caps.Caps2 & D3DCAPS2_FULLSCREENGAMMA)
	{
		static real last_gamma_power= 1.0f;
		real gamma_power= rasterizer_cinematices_globals_get_gamma_power();
		real bloom_override_amount= 0.0f;
		real bloom_override_gamma_power= 1.0f;

		scenario_get_fog_bloom_override_gamma_settings(&bloom_override_amount, &bloom_override_gamma_power);
		if (bloom_override_amount > 0.0f)
		{
			gamma_power= (bloom_override_gamma_power - gamma_power) * PIN(bloom_override_amount, 0.0f, 1.0f) + gamma_power;
		}
		if (gamma_power < 0.1f)
		{
			gamma_power= 1.0f;
		}
		if (last_gamma_power != gamma_power)
		{
			D3DGAMMARAMP ramp;

			for (long i= 0; i < 256; i++)
			{
				real value= pow(i / 255.0f, gamma_power) * 255.0f;
				word ramp_value= (word)value << 8;

				ramp.red[i]= ramp_value;
				ramp.green[i]= ramp_value;
				ramp.blue[i]= ramp_value;
			}
			global_d3d_device->SetGammaRamp(0, 0, &ramp);
			last_gamma_power= gamma_power;
		}
	}
	global_rasterizer_state.light.unknown189= false;
	global_rasterizer_state.light.rendering_lightmap_shadows= false;
	rasterizer_globals.geometry_decompression_dirty= true;
	rasterizer_globals.particle_constants_dirty= true;
	c_prt_manager::init_frame();
}

void rasterizer_setup_viewproj_xform(bool first_person_scale, bool reset_depth_range, render_projection const *projection, real *result)
{
	static bool last_first_person_scale;
	bool success= true;
	real result_storage[16];

	if (reset_depth_range)
	{
		D3DVIEWPORT8 viewport;

		RASTERIZER_DX9_CALL(global_d3d_device->GetViewport(&viewport));
		viewport.MinZ= 0.0f;
		viewport.MaxZ= 1.0f;
		RASTERIZER_DX9_CALL(global_d3d_device->SetViewport(&viewport));
	}

	{
		render_projection const *view_projection= projection ? projection : &global_window_parameters.projection;

		if (!result)
		{
			result= result_storage;
		}

		{
			real const *world_to_view= view_projection->world_to_view.n[0];
			real const (*projection_matrix)[4]= view_projection->projection_matrix;
			real z_scale= FALSE ? 16777215.0f / global_window_parameters.camera.z_far : 1.0f;
			long j;
			long i;
			long k= 0;

			for (i= 0; i < 4; i++)
			{
				for (j= 0; j < 4; j++)
				{
					match_assert(THIS_FILE, 2341, k>=0 && k<16);
					result[k]= (projection_matrix[0][i] * world_to_view[j*3 + 0] + projection_matrix[1][i] * world_to_view[j*3 + 1] + projection_matrix[2][i] * world_to_view[j*3 + 2]) * z_scale;
					k++;
				}
				match_assert(THIS_FILE, 2345, (k - 1)>=0 && (k - 1)<16);
				result[k - 1]+= projection_matrix[3][i] * z_scale;
			}
		}
		if (first_person_scale)
		{
			for (long i= 0; i < 16; i++)
			{
				result[i]*= rasterizer_debug_options.first_person_w_scale;
			}
		}
		if (result == result_storage && first_person_scale != last_first_person_scale)
		{
			rasterizer_submit_vertex_shader_constants(0, result, 4, true);
			csmemcpy(window_vertex_shader_constants, result, sizeof(result_storage));
			last_first_person_scale= first_person_scale;
		}
	}
}

void rasterizer_setup_windows_vertex_shader_constants(bool is_texture_camera, render_camera const &camera, render_projection const &projection, long rasterizer_target)
{
	bool success= true;
	real vsh_constants__window[4*VSH_CONSTANTS__WINDOW_COUNT];
	real viewport_width= (real)(camera.viewport_bounds.x1 - camera.viewport_bounds.x0);
	real viewport_height= (real)(camera.viewport_bounds.y1 - camera.viewport_bounds.y0);
	real x0= (real)camera.viewport_bounds.x0;
	real y0= (real)camera.viewport_bounds.y0;
	real viewport_scale= is_texture_camera && !g_render_texture_camera_view ? PIN(g_render_texture_camera_scale, 0.0625f, 1.0f) : stencilshadow_control.viewport_scale;
	real window_offset= 0.03125f;

	if (rasterizer_target == _rasterizer_target_dynamic_environment_map)
	{
		viewport_width= (real)g_dynamic_environment_map_resolution;
		viewport_height= (real)g_dynamic_environment_map_resolution;
		x0= 0.0f;
		y0= 0.0f;
		viewport_scale= 1.0f;
		window_offset= 0.0f;
	}

	{
		D3DVIEWPORT8 viewport;

		viewport.X= camera.viewport_bounds.x0;
		viewport.Y= camera.viewport_bounds.y0;
		viewport.Width= (DWORD)viewport_width;
		viewport.Height= (DWORD)viewport_height;
		viewport.MinZ= 0.0f;
		viewport.MaxZ= 1.0f;
		RASTERIZER_DX9_CALL(global_d3d_device->SetViewport(&viewport));
	}

	rasterizer_setup_viewproj_xform(false, false, &projection, vsh_constants__window);
	vsh_constants__window[16]= projection.view_to_world.forward.i;
	vsh_constants__window[17]= projection.view_to_world.forward.j;
	vsh_constants__window[18]= projection.view_to_world.forward.k;
	vsh_constants__window[19]= 1.0f;
	vsh_constants__window[20]= projection.view_to_world.left.i;
	vsh_constants__window[21]= projection.view_to_world.left.j;
	vsh_constants__window[22]= projection.view_to_world.left.k;
	vsh_constants__window[23]= 0.5f;
	vsh_constants__window[24]= projection.view_to_world.up.i;
	vsh_constants__window[25]= projection.view_to_world.up.j;
	vsh_constants__window[26]= projection.view_to_world.up.k;
	vsh_constants__window[27]= 2.0f;
	vsh_constants__window[28]= camera.position.x;
	vsh_constants__window[29]= camera.position.y;
	vsh_constants__window[30]= camera.position.z;
	vsh_constants__window[31]= 767.8125f;
	vsh_constants__window[32]= (viewport_width * 0.5f) * viewport_scale;
	vsh_constants__window[33]= 0.0f;
	vsh_constants__window[34]= 0.0f;
	vsh_constants__window[35]= ((viewport_width + 1.0f) * 0.5f + x0) * viewport_scale + window_offset;
	vsh_constants__window[36]= 0.0f;
	vsh_constants__window[37]= (-viewport_height * 0.5f) * viewport_scale;
	vsh_constants__window[38]= 0.0f;
	vsh_constants__window[39]= ((viewport_height + 1.0f) * 0.5f + y0) * viewport_scale + window_offset;
	vsh_constants__window[40]= (viewport_width * 0.5f) * viewport_scale;
	vsh_constants__window[41]= (-viewport_height * 0.5f) * viewport_scale;
	vsh_constants__window[42]= camera.z_far - camera.z_near;
	vsh_constants__window[43]= 1.0f / (camera.z_far - camera.z_near);
	vsh_constants__window[44]= (viewport_width * 0.5f + x0) * viewport_scale + 0.5f;
	vsh_constants__window[45]= (viewport_height * 0.5f + y0) * viewport_scale + 0.5f;
	vsh_constants__window[46]= 0.0f;
	vsh_constants__window[47]= 0.0f;
	rasterizer_submit_vertex_shader_constants(0, vsh_constants__window, VSH_CONSTANTS__WINDOW_COUNT, true);
	csmemcpy(window_vertex_shader_constants, vsh_constants__window, sizeof(vsh_constants__window));
}

void rasterizer_restore_windows_vertex_shader_constants(void)
{
	rasterizer_submit_vertex_shader_constants(0, window_vertex_shader_constants, VSH_CONSTANTS__WINDOW_COUNT, true);
}

bool rasterizer_window_begin(rasterizer_window_begin_parameters const *parameters)
{
	match_assert(THIS_FILE, 2628, parameters);
	match_assert(THIS_FILE, 2629, g_rasterizer_window_stack_top<RASTERIZER_MAX_NESTED_WINDOW_DEPTH);
	g_rasterizer_window_stack_top++;
	g_window_parameters_stack[g_rasterizer_window_stack_top]= *parameters;
	rasterizer_setup_window(&g_window_parameters_stack[g_rasterizer_window_stack_top]);

	return true;
}

static void rasterizer_setup_window(rasterizer_window_begin_parameters const *parameters)
{
	bool success= true;

	global_window_parameters= *parameters;
	if (rasterizer_debug_options.tiny && parameters->window_index != NONE)
	{
		rasterizer_clear(_rasterizer_clear_target | _rasterizer_clear_z | _rasterizer_clear_stencil, 0, 1.0f, 0);
		global_window_parameters.camera.viewport_bounds.x0= (global_window_parameters.camera.viewport_bounds.x0 + 3 * global_window_parameters.camera.viewport_bounds.x1) / 4;
		global_window_parameters.camera.viewport_bounds.y0= (global_window_parameters.camera.viewport_bounds.y0 + 3 * global_window_parameters.camera.viewport_bounds.y1) / 4;
	}
	switch (parameters->rasterizer_target)
	{
	case _rasterizer_target_render_primary:
	case _rasterizer_target_dynamic_environment_map:
		global_rasterizer_state.rasterizer_target= _rasterizer_target_render_primary;
		break;
	case _rasterizer_target_texture_accumulate:
		global_rasterizer_state.rasterizer_target= _rasterizer_target_render_secondary;
		break;
	default:
		match_unreachable(THIS_FILE, 2517);
		break;
	}
	if (!parameters->rasterizer_target)
	{
		match_assert(THIS_FILE, 2522, parameters->camera.z_near!=0.0f);
	}
	else
	{
		rasterizer_profile_enable(false);
	}
	match_assert(THIS_FILE, 2530, global_d3d_device);
	rasterizer_set_stencil_mode(_rasterizer_stencil_mode_none);
	if (true)
	{
		_cull_front= D3DCULL_CW;
		_cull_back= D3DCULL_CCW;
	}
	else
	{
		_cull_front= D3DCULL_CCW;
		_cull_back= D3DCULL_CW;
	}
	rasterizer_setup_windows_vertex_shader_constants(parameters->is_texture_camera, parameters->camera, parameters->projection, parameters->rasterizer_target);
	rasterizer_profile_begin(_rasterizer_profile_clear);
	switch (global_window_parameters.clear_mode)
	{
	case _rasterizer_window_clear_none:
		rasterizer_set_target((short)global_rasterizer_state.rasterizer_target, 0, true);
		break;
	case _rasterizer_window_clear_color:
	case _rasterizer_window_clear_fog_color:
	{
		long flags= _rasterizer_clear_target;
		unsigned long clear_color= 0;

		flags|= _rasterizer_clear_z | _rasterizer_clear_stencil;
		clear_color= real_rgb_color_to_pixel32(&global_window_parameters.clear_color);
		rasterizer_set_target((short)global_rasterizer_state.rasterizer_target, 0, true);
		rasterizer_clear(flags, clear_color, 1.0f, 0);
		break;
	}
	default:
		match_unreachable(THIS_FILE, 2598);
		break;
	}
	rasterizer_profile_end(_rasterizer_profile_clear);
	rasterizer_submit_renderstate(D3DRS_FILLMODE, rasterizer_debug_options.wireframe_enabled ? D3DFILL_WIREFRAME : D3DFILL_SOLID);
	rasterizer_shader_submit_reset();
	if (parameters->fog_valid)
	{
		rasterizer_window_set_fog(&parameters->fog);
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_window_begin failed");
	}
}

void rasterizer_window_get_fog(s_render_fog *fog)
{
	match_assert(THIS_FILE, 2642, fog);
	*fog= global_window_parameters.fog;
}

void rasterizer_window_set_fog(s_render_fog const *fog)
{
	bool success= true;

	match_assert(THIS_FILE, 2654, fog);
	global_window_parameters.fog= *fog;
	rasterizer_fog_scene_begin(&global_window_parameters.fog, &render.camera.position, &render.camera.forward);
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_fog failed");
	}
}

bool rasterizer_scene_begin(rasterizer_scene_begin_parameters const *parameters)
{
	bool success= true;

	match_assert(THIS_FILE, 2676, parameters);
	match_assert(THIS_FILE, 2677, global_d3d_device);
	global_scene_parameters= *parameters;
	global_rasterizer_state.selfibloomination= false;
	rasterizer_globals.z_near_value= rasterizer_distance_to_z_value(rasterizer_globals.clip_planes.z_near, _rasterizer_z_value_z_buffer);
	rasterizer_globals.z_far_value= rasterizer_distance_to_z_value(rasterizer_globals.clip_planes.z_far, _rasterizer_z_value_z_buffer);
	if (parameters->depth_range == _render_scene_depth_range_far || parameters->depth_range == _render_scene_depth_range_near)
	{
		if (parameters->depth_range == _render_scene_depth_range_far)
		{
			rasterizer_globals.z_near_value= rasterizer_distance_to_z_value(parameters->depth, _rasterizer_z_value_z_buffer);
		}
		else if (parameters->depth_range == _render_scene_depth_range_near)
		{
			rasterizer_globals.z_far_value= rasterizer_distance_to_z_value(parameters->depth, _rasterizer_z_value_z_buffer);
			global_rasterizer_state.rasterizer_target= _rasterizer_target_render_secondary;
			rasterizer_set_target((short)global_rasterizer_state.rasterizer_target, 0, true);
			rasterizer_clear(_rasterizer_clear_target | _rasterizer_clear_z | _rasterizer_clear_stencil, 0, 1.0f, 0);
		}
	}
	rasterizer_set_z_clipping(false, 0.0f, 0.0f);
	rasterizer_transparent_geometry_begin();
	g_screen_distortion_distance= 0.0f;

	return success;
}

bool rasterizer_scene_end(void)
{
	bool success= true;

	rasterizer_transparent_geometry_end();
	if (global_scene_parameters.depth_range)
	{
		global_rasterizer_state.rasterizer_target= _rasterizer_target_render_primary;
		rasterizer_globals.z_near_value= 0.0f;
		rasterizer_globals.z_far_value= 1.0f;
		rasterizer_set_target((short)global_rasterizer_state.rasterizer_target, 0, true);
		rasterizer_set_z_clipping(false, 0.0f, 0.0f);
	}

	return success;
}

void rasterizer_render_scene(bool lightmaps_only)
{
	profile_attribute_enter_private(_profile_system_render, _profile_render_subsystem_rasterizer);
	rasterizer_shader_signal_new_view();
	if (stencilshadow_control.bump_mode_debug)
	{
		render_scene(_render_scene_type_stencil_shadows, false, false, false, _render_pass_all, _render_scene_depth_range_all, 0.0f);
	}
	else if (rasterizer_debug_options.debug_view)
	{
		render_scene(_render_scene_type_debug_view, false, false, false, _render_pass_all, _render_scene_depth_range_all, 0.0f);
	}
	else if (stencilshadow_control.shader_profile_mode > 0 && !(FLAG(stencilshadow_control.shader_profile_mode) & 0xC0))
	{
		render_scene(_render_scene_type_untextured, true, false, false, _render_pass_all, _render_scene_depth_range_all, 0.0f);
	}
	else if (global_window_parameters.rasterizer_target == _rasterizer_target_dynamic_environment_map)
	{
		render_scene(_render_scene_type_normal, true, false, false, _render_pass_all, _render_scene_depth_range_all, 0.0f);
	}
	else
	{
		bool lens_flares= !lightmaps_only && global_frame_parameters.frame_type != _render_frame_screenshot_page_bloom;
		bool screen_effects= !lightmaps_only && global_frame_parameters.frame_type != _render_frame_screenshot_page_no_bloom && rasterizer_is_fullscreen();

		render_scene(_render_scene_type_normal, true, lens_flares, screen_effects, _render_pass_all, _render_scene_depth_range_all, 0.0f);
	}
	profile_attribute_exit_private(_profile_system_render, _profile_render_subsystem_rasterizer);
}

void rasterizer_global_bloom_initialize_for_new_map(void)
{
	if (!shell_application_type())
	{
		return;
	}

	match_assert(THIS_FILE, 2805, rasterizer_bloom_globals!=NULL);
	/* this clears no more than the size of the pointer */
	csmemset(rasterizer_bloom_globals, 0, sizeof(rasterizer_bloom_globals));
	rasterizer_bloom_globals->values.brightness_bounds.max= 0.5f;
	rasterizer_bloom_globals->values.overbright_bounds.max= 0.5f;
	rasterizer_bloom_globals->cinematic_values.brightness_bounds.max= 0.5f;
	rasterizer_bloom_globals->cinematic_values.overbright_bounds.max= 0.5f;
	rasterizer_bloom_override_globals_initialize_for_new_map();
}

void rasterizer_global_bloom_enter_cinematics(bool enter)
{
	match_assert(THIS_FILE, 2834, rasterizer_bloom_globals!=NULL);
	rasterizer_bloom_globals->in_cinematics= enter;
}

void rasterizer_global_bloom_set_brightness(real brightness, real overbright, real time)
{
	real current_brightness;
	real current_overbright;
	real current_time= (real)rasterizer_time_get();

	rasterizer_get_bloom_values(&current_brightness, &current_overbright);
	time= MAX(0.0f, time);
	match_assert(THIS_FILE, 2851, rasterizer_bloom_globals!=NULL);
	rasterizer_bloom_globals->values.time_bounds.min= current_time;
	rasterizer_bloom_globals->values.time_bounds.max= current_time + time;
	rasterizer_bloom_globals->values.brightness_bounds.min= current_brightness;
	rasterizer_bloom_globals->values.brightness_bounds.max= brightness;
	rasterizer_bloom_globals->values.overbright_bounds.min= current_overbright;
	rasterizer_bloom_globals->values.overbright_bounds.max= overbright;
}

void rasterizer_global_bloom_set_cinematic_brightness(real brightness, real overbright, real time)
{
	real current_brightness;
	real current_overbright;
	real current_time= (real)rasterizer_time_get();

	rasterizer_get_bloom_values(&current_brightness, &current_overbright);
	time= MAX(0.0f, time);
	match_assert(THIS_FILE, 2875, rasterizer_bloom_globals!=NULL);
	rasterizer_bloom_globals->cinematic_values.time_bounds.min= current_time;
	rasterizer_bloom_globals->cinematic_values.time_bounds.max= current_time + time;
	rasterizer_bloom_globals->cinematic_values.brightness_bounds.min= current_brightness;
	rasterizer_bloom_globals->cinematic_values.brightness_bounds.max= brightness;
	rasterizer_bloom_globals->cinematic_values.overbright_bounds.min= current_overbright;
	rasterizer_bloom_globals->cinematic_values.overbright_bounds.max= overbright;
}

static void rasterizer_get_bloom_values(real *brightness, real *overbright)
{
	real current_time= (real)rasterizer_time_get();
	real current_brightness= 0.0f;
	real current_overbright= 0.0f;
	real_bounds2d const *time_bounds= NULL;
	real_bounds2d const *brightness_bounds= NULL;
	real_bounds2d const *overbright_bounds= NULL;

	match_assert(THIS_FILE, 2897, rasterizer_bloom_globals!=NULL);
	if (rasterizer_bloom_globals->in_cinematics)
	{
		time_bounds= &rasterizer_bloom_globals->cinematic_values.time_bounds;
		brightness_bounds= &rasterizer_bloom_globals->cinematic_values.brightness_bounds;
		overbright_bounds= &rasterizer_bloom_globals->cinematic_values.overbright_bounds;
	}
	else
	{
		time_bounds= &rasterizer_bloom_globals->values.time_bounds;
		brightness_bounds= &rasterizer_bloom_globals->values.brightness_bounds;
		overbright_bounds= &rasterizer_bloom_globals->values.overbright_bounds;
	}
	match_assert(THIS_FILE, 2911, time_bounds);
	match_assert(THIS_FILE, 2912, brightness_bounds);
	match_assert(THIS_FILE, 2913, overbright_bounds);
	if (current_time <= time_bounds->min)
	{
		current_brightness= brightness_bounds->min;
		current_overbright= overbright_bounds->min;
	}
	else if (current_time > time_bounds->max)
	{
		current_brightness= brightness_bounds->max;
		current_overbright= overbright_bounds->max;
	}
	else if (time_bounds->max - time_bounds->min > 0.0001f)
	{
		real t= (current_time - time_bounds->min) / (time_bounds->max - time_bounds->min);

		current_brightness= (brightness_bounds->max - brightness_bounds->min) * t + brightness_bounds->min;
		current_overbright= (overbright_bounds->max - overbright_bounds->min) * t + overbright_bounds->min;
	}
	else
	{
		current_brightness= brightness_bounds->max;
		current_overbright= overbright_bounds->max;
	}
	*brightness= current_brightness;
	*overbright= current_overbright;
}

void rasterizer_postprocess_scene(long user_index, bool draw_lens_flares, bool draw_bloom)
{
	bool success= true;

	rasterizer_profile_begin(_rasterizer_profile_screen_effect);
	rasterizer_profile_insert_section_begin("screen effects", NULL);
	rasterizer_shader_submit_reset();
	RASTERIZER_DX9_CALL(global_d3d_device->StretchRect(global_d3d_surface_render_primary, NULL, global_d3d_surface_render_resolved, NULL, D3DTEXF_NONE));
	rasterizer_globals.unknownD5= true;
	if (draw_bloom && !rasterizer_debug_options.solid_color_mode)
	{
		real bloom_brightness= 0.0f;
		real bloom_overbright= 0.0f;
		real bloom_threshold= rasterizer_debug_options.bloom_default_threshold;

		rasterizer_get_bloom_values(&bloom_brightness, &bloom_overbright);
		if (global_window_parameters.autoexposure_settings)
		{
			bloom_threshold*= 1.0f - (1.0f - global_window_parameters.autoexposure_settings->get_white_reference()) * rasterizer_debug_options.dynamic_gamma_bloom_scale;
		}
		if (bloom_brightness > 0.0f)
		{
			real bloom_blur_amount= 3.992f;
			real bloom_box_factor= 0.25f;
			real bloom_max_factor= 0.0f;

			bloom_brightness= PIN(0.5f * bloom_brightness * (1.0f + bloom_overbright), 0.0f, 1.0f);
			if (render.fog.bloom_override_amount > 0.0f)
			{
				bloom_threshold= (render.fog.bloom_override_threshold - bloom_threshold) * render.fog.bloom_override_amount + bloom_threshold;
				bloom_brightness= (render.fog.bloom_override_brightness - bloom_brightness) * render.fog.bloom_override_amount + bloom_brightness;
			}
			if (rasterizer_debug_options.pad4 == 0x1000)
			{
				error(_error_log, ">>> BLOOM BLUR AMOUNT= %f", bloom_blur_amount);
				error(_error_log, ">>> BLOOM THRESHOLD=   %f", bloom_threshold);
				error(_error_log, ">>> BLOOM BRIGHTNESS=  %f", bloom_brightness);
				error(_error_log, ">>> BLOOM BOXFACTOR=   %f", bloom_box_factor);
				error(_error_log, ">>> BLOOM MAXFACTOR=   %f", bloom_max_factor);
				rasterizer_debug_options.pad4= 0;
			}
			rasterizer_profile_insert_section_begin("bloom", NULL);
			rasterizer_bloom(bloom_blur_amount, bloom_threshold, bloom_brightness, bloom_box_factor, bloom_max_factor, true, global_frame_parameters.frame_type == _render_frame_screenshot_page_bloom);
			rasterizer_profile_insert_section_end();
		}
	}

	long target= _rasterizer_target_render_resolved;

	if (global_scenario && !rasterizer_multiple_page_screenshot_in_progress() && !global_window_parameters.is_texture_camera && !global_scene_parameters.depth_range && rasterizer_debug_options.screen_effects)
	{
		if (cinematic_in_progress())
		{
			rasterizer_screen_effect_parameters_OLD const *cinematic_parameters= NULL;

			cinematic_parameters= rasterizer_screen_effect_get_cinematic_parameters(cinematic_parameters);
			if (cinematic_parameters)
			{
				if (cinematic_parameters->depth_of_field_enabled && cinematic_parameters->depth_of_field_separation_distance > 0.0f)
				{
					rasterizer_depth_of_field(cinematic_parameters->depth_of_field_near_blur, cinematic_parameters->depth_of_field_far_blur, cinematic_parameters->depth_of_field_separation_distance);
				}
				if (cinematic_parameters->crossfade_amount > 0.0f)
				{
					rasterizer_profile_insert_section_begin("crossfade", NULL);
					rasterizer_crossfade(cinematic_parameters->crossfade_amount, cinematic_parameters->crossfade_exponent);
					rasterizer_profile_insert_section_end();
				}
			}
		}

		if (global_scenario->screen_effect_references.count > 0)
		{
			s_rasterizer_screen_effect_vertex mesh_vertices[4];
			long reference_index;
			long viewport_width= global_window_parameters.camera.viewport_bounds.x1 - global_window_parameters.camera.viewport_bounds.x0;
			long viewport_height= global_window_parameters.camera.viewport_bounds.y1 - global_window_parameters.camera.viewport_bounds.y0;
			real offset_x= -0.5f / viewport_width;
			real offset_y= -0.5f / viewport_height;

			set_real_point2d(&mesh_vertices[0].position, -1.0f + offset_x, 1.0f + offset_y);
			set_real_point2d(&mesh_vertices[1].position, 1.0f + offset_x, 1.0f + offset_y);
			set_real_point2d(&mesh_vertices[2].position, -1.0f + offset_x, -1.0f + offset_y);
			set_real_point2d(&mesh_vertices[3].position, 1.0f + offset_x, -1.0f + offset_y);
			set_real_point2d(&mesh_vertices[0].texcoord, 0.0f, 0.0f);
			set_real_point2d(&mesh_vertices[1].texcoord, 1.0f, 0.0f);
			set_real_point2d(&mesh_vertices[2].texcoord, 0.0f, 1.0f);
			set_real_point2d(&mesh_vertices[3].texcoord, 1.0f, 1.0f);
			for (reference_index= 0; reference_index < global_scenario->screen_effect_references.count; reference_index++)
			{
				s_scenario_screen_effect_reference const *reference= TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->screen_effect_references, reference_index, s_scenario_screen_effect_reference);

				if (reference->screen_effect.index != NONE && (reference->runtime_primary_input_interpolator_index != NONE || reference->runtime_secondary_input_interpolator_index != NONE))
				{
					real external_inputs[4]= { 0.0f, 0.0f, 0.0f, 0.0f };

					if (reference->runtime_primary_input_interpolator_index != NONE)
					{
						external_inputs[0]= scenario_interpolator_get_current_value(reference->runtime_primary_input_interpolator_index);
					}
					if (reference->runtime_secondary_input_interpolator_index != NONE)
					{
						external_inputs[1]= scenario_interpolator_get_current_value(reference->runtime_secondary_input_interpolator_index);
					}
					if (external_inputs[0] != 0.0f || external_inputs[1] != 0.0f)
					{
						target= rasterizer_screen_effect_draw(reference->screen_effect.index, external_inputs, 2, 2, mesh_vertices);
					}
				}
			}
		}
	}
	rasterizer_profile_insert_section_end();
	rasterizer_profile_end(_rasterizer_profile_screen_effect);
	if (draw_lens_flares)
	{
		target= rasterizer_sun_glows_draw(target);
	}
	rasterizer_fullscreen_quad_copy_target_to_display(target);
}

void rasterizer_postprocess_frame(void)
{
}

void rasterizer_window_end(void)
{
	bool success= true;

	match_assert(THIS_FILE, 3163, global_d3d_device);
	if (global_window_parameters.rasterizer_target)
	{
		rasterizer_profile_enable(true);
	}
	match_assert(THIS_FILE, 3209, g_rasterizer_window_stack_top>=0);
	if (--g_rasterizer_window_stack_top >= 0)
	{
		real_rectangle2d frustum_bounds;

		rasterizer_setup_window(&g_window_parameters_stack[g_rasterizer_window_stack_top]);
		render.player_window_index= g_window_parameters_stack[g_rasterizer_window_stack_top].window_index;
		render.fog= g_window_parameters_stack[g_rasterizer_window_stack_top].fog;
		render.camera= g_window_parameters_stack[g_rasterizer_window_stack_top].camera;
		render_camera_build_viewport_frustum_bounds(&render.camera, &frustum_bounds);
		render_camera_build_projection(&render.camera, &frustum_bounds, &render.projection);
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_window_end failed");
	}
}

void rasterizer_frame_end(void)
{
	bool success= true;

	match_assert(THIS_FILE, 3240, global_d3d_device);
	g_rasterizer_report_shader_code= false;
	RASTERIZER_DX9_CALL(global_d3d_device->EndScene());
	if (rasterizer_debug_options.frame_dump)
	{
		rasterizer_debug_options.frame_dump= false;
	}
	rasterizer_profile_frame_end();
	current_vertex_shader_index= NONE;
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_frame_end failed");
	}
}

void rasterizer_set_dirty_message(rectangle2d const *bounds, byte const *message, long pixel_intensity_scale)
{
	match_assert(THIS_FILE, 3283, bounds);
	match_assert(THIS_FILE, 3284, pixel_intensity_scale>0 && pixel_intensity_scale<256);
	dirty_message= message;
	dirty_message_bounds= *bounds;
	dirty_message_pixel_intensity_scale= pixel_intensity_scale;
}

real rasterizer_get_display_aspect_ratio(void)
{
	real aspect_ratio= rasterizer_globals.width * rasterizer_globals.render_scale / rasterizer_globals.height;

	return aspect_ratio;
}

void rasterizer_present(bitmap_data *screenshot_bitmap, bool depth_buffer)
{
	bool success= true;

	match_assert(THIS_FILE, 3377, global_d3d_device);
	rasterizer_globals.unknownD5= false;
	if (screenshot_bitmap && screenshot_bitmap->base_address)
	{
		rectangle2d screenshot_bounds= rasterizer_globals.screen_bounds;
		long screenshot_width;
		long screenshot_height;

		if (success)
		{
			/* the text is all that is left of the call before it */
			if (!success)
			{
				error(_error_silent, "### D3DXLoadSurfaceFromSurface failed");
			}
		}

		screenshot_bounds.x1= MIN(screenshot_bounds.x1, screenshot_bounds.x0 + screenshot_bitmap->width);
		screenshot_bounds.y1= MIN(screenshot_bounds.y1, screenshot_bounds.y0 + screenshot_bitmap->height);
		screenshot_width= screenshot_bounds.x1 - screenshot_bounds.x0;
		screenshot_height= screenshot_bounds.y1 - screenshot_bounds.y0;
		match_assert(THIS_FILE, 3403, screenshot_width>0 && screenshot_width<=screenshot_bitmap->width);
		match_assert(THIS_FILE, 3404, screenshot_height>0 && screenshot_height<=screenshot_bitmap->height);
		if ((screenshot_bitmap->format == _bitmap_format_a8r8g8b8 || screenshot_bitmap->format == _bitmap_format_x8r8g8b8) && screenshot_bitmap->mipmap_count == 0)
		{
			D3DLOCKED_RECT d3d_locked_rect;

			RASTERIZER_DX9_CALL(global_d3d_surface_screenshot->LockRect(&d3d_locked_rect, NULL, D3DLOCK_READONLY));
			if (success && d3d_locked_rect.pBits)
			{
				long screenshot_pitch= bitmap_format_get_bits_per_pixel(screenshot_bitmap->format) * screenshot_width / 8;
				long row;

				match_assert(THIS_FILE, 3418, d3d_locked_rect.Pitch>=screenshot_pitch);
				for (row= 0; row < screenshot_height; row++)
				{
					void *destination_pixels= bitmap_2d_address(screenshot_bitmap, 0, (short)row, 0);
					void const *source_pixels= (byte *)d3d_locked_rect.pBits + d3d_locked_rect.Pitch * row;

					csmemcpy(destination_pixels, source_pixels, screenshot_pitch);
				}
				RASTERIZER_DX9_CALL(global_d3d_surface_screenshot->UnlockRect());
			}
			else
			{
				error(_error_silent, "### Failed to lock screenshot surface");
			}
		}
		else
		{
			error(_error_silent, "### ERROR rasterizer_present: invalid bitmap");
			success= false;
		}

		rasterizer_submit_render_target(global_d3d_surface_render_primary, k_rasterizer_submit_unchanged, true);
		rasterizer_clear(0, 0xFFFFFFFF, 0.0f, 0);
	}

	rasterizer_synchronize_textures();
	RASTERIZER_DX9_CALL(global_d3d_device->Present(NULL, NULL, window_globals.hWndPresentTarget, NULL));
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_present failed");
		rasterizer_globals.device_lost= true;
	}
	else
	{
		rasterizer_report_texture_usage();
		rasterizer_display_dirty_message();
		rasterizer_globals.frame_index++;
		rasterizer_particles_frame_end();
		if (!rasterizer_loading_screen_active())
		{
			rasterizer_preload_queued_textures();
		}
	}
}

static void rasterizer_display_dirty_message(void)
{
	bool success= true;

	match_assert(THIS_FILE, 3298, global_d3d_device);
	if (dirty_message && dirty_message_bounds.x0 >= 0 && dirty_message_bounds.y0 >= 0 && dirty_message_bounds.x1 <= rasterizer_get_target_width() && dirty_message_bounds.y1 <= rasterizer_get_target_height())
	{
		IDirect3DSurface9 *d3d_surface= NULL;
		D3DSURFACE_DESC9 d3d_surfacedesc;

		RASTERIZER_DX9_CALL(global_d3d_device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &d3d_surface));
		RASTERIZER_DX9_CALL(d3d_surface->GetDesc(&d3d_surfacedesc));
		if (success && (d3d_surfacedesc.Format == D3DFMT_X8R8G8B8 || d3d_surfacedesc.Format == D3DFMT_A8R8G8B8))
		{
			D3DLOCKED_RECT d3d_locked_rect;

			RASTERIZER_DX9_CALL(d3d_surface->LockRect(&d3d_locked_rect, NULL, D3DLOCK_READONLY));
			if (success && d3d_locked_rect.pBits)
			{
				long width= dirty_message_bounds.x1 - dirty_message_bounds.x0;
				long height= dirty_message_bounds.y1 - dirty_message_bounds.y0;
				long y;
				long x;

				for (y= 0; y < height; y++)
				{
					for (x= 0; x < width; x++)
					{
						byte value= PIN(dirty_message[y * width + x] * dirty_message_pixel_intensity_scale, 0, 255);
						unsigned long color= (value << 24) | (value << 16) | (value << 8) | value;

						((unsigned long *)((byte *)d3d_locked_rect.pBits + (dirty_message_bounds.y0 + y) * d3d_locked_rect.Pitch))[dirty_message_bounds.x0 + x]= color;
					}
				}
				RASTERIZER_DX9_CALL(d3d_surface->UnlockRect());
			}
			else
			{
				error(_error_silent, "### ERROR rasterizer_present: failed to lock backbuffer surface");
				success= false;
			}
		}
		else
		{
			error(_error_silent, "### ERROR rasterizer_present: failed to get backbuffer surface");
			success= false;
		}
		d3d_surface->Release();
	}
}

void rasterizer_dispose(void)
{
	bool success= true;

	if (!shell_application_type())
	{
		return;
	}

	rasterizer_preload_shaders_dispose();
	rasterizer_screen_effect_stop();
	rasterizer_particles_dispose();
	rasterizer_primary_targets_dispose();
	rasterizer_secondary_targets_dispose();
	rasterizer_targets_dispose();
	rasterizer_default_bitmaps_dispose();
	rasterizer_transparent_geometry_dispose();
	rasterizer_vertex_shaders_dispose();
	rasterizer_dynavobgeom_dispose();
	rasterizer_screen_effect_dispose();
	rasterizer_vertex_shaders_unused_dispose();
	rasterizer_weather_shaders_dispose();
	rasterizer_debug_dispose();
	rasterizer_text_cache_dispose();
	rasterizer_profile_dispose();
	rasterizer_widgets_dispose();
	rasterizer_porn_dof_dispose();
	rasterizer_cinematics_dispose();
	texture_cache_delete();
	geometry_cache_delete();
	rasterizer_occlusion_dispose();
	rasterizer_text_shaders_dispose();
	rasterizer_shader_submit_new_dispose();
	if (global_d3d_device)
	{
		global_d3d_device->Release();
		global_d3d_device= NULL;
	}
	if (global_d3d_object)
	{
		global_d3d_object->Release();
		global_d3d_object= NULL;
	}
	if (rasterizer_globals.display_settings_changed)
	{
		bool restored= rasterizer_restore_display_settings(0);

		success= success && restored;
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_dispose failed");
	}
}

static bool rasterizer_restore_display_settings(DWORD flags)
{
	bool success= true;

	if (rasterizer_globals.saved_display_settings_valid)
	{
		bool different= true;

		if (flags == 0)
		{
			DEVMODEW current_settings;
			bool valid;

			csmemset(&current_settings, 0, sizeof(current_settings));
			current_settings.dmSize= sizeof(current_settings);
			current_settings.dmDriverExtra= 0;
			current_settings.dmFields= DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
			valid= EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &current_settings) != 0;
			if (valid && current_settings.dmBitsPerPel == SAVED_DISPLAY_SETTINGS.dmBitsPerPel && current_settings.dmPelsWidth == SAVED_DISPLAY_SETTINGS.dmPelsWidth && current_settings.dmPelsHeight == SAVED_DISPLAY_SETTINGS.dmPelsHeight && current_settings.dmDisplayFrequency == SAVED_DISPLAY_SETTINGS.dmDisplayFrequency)
			{
				different= false;
			}
		}

		if (different)
		{
			LONG result;

			error(_error_silent, "resetting display settings");
			SAVED_DISPLAY_SETTINGS.dmFields= DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY;
			result= ChangeDisplaySettingsW(&SAVED_DISPLAY_SETTINGS, flags);
			if (result != DISP_CHANGE_SUCCESSFUL)
			{
				error(_error_silent, "ChangeDisplaySettings failed: 0x%8x", result);
				success= false;
			}
		}
	}

	return success;
}

void rasterizer_wait_until_vblank(void)
{
}

void rasterizer_set_vblank_callback(rasterizer_vblank_proc vblank_proc)
{
}

void rasterizer_set_wait_callback(rasterizer_wait_proc wait_proc)
{
}

bool rasterizer_wait_complete(void)
{
	bool pending= false;

	return !pending;
}

long rasterizer_vblank_callback(void const *data)
{
	return 0;
}

void rasterizer_crash_gpu(void)
{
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

bool rasterizer_dump_target_to_bmp_file_safe(short rasterizer_target, char const *file_name)
{
	bool success= false;
	IDirect3DSurface9 *surface= NULL;

	if (file_name && rasterizer_globals.initialized)
	{
		switch (rasterizer_target)
		{
		case _rasterizer_target_render_primary:
			surface= global_d3d_surface_render_primary;
			break;
		case _rasterizer_target_display:
			break;
		default:
			error(_error_silent, "unsupported target");
			break;
		}
		if (surface)
		{
			s_file_reference bmp_file;

			if (file_reference_create_from_path(&bmp_file, file_name, false) && file_exists(&bmp_file))
			{
				file_delete(&bmp_file);
			}
			success= rasterizer_dump_surface_to_bmp_file_safe(surface, file_name);
		}
	}

	return success;
}

void rasterizer_set_framebuffer_blend_function(short framebuffer_blend_function)
{
	static long const srcblend_table[NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS + 1]=
	{
		D3DBLEND_SRCALPHA,
		D3DBLEND_DESTCOLOR,
		D3DBLEND_DESTCOLOR,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		0,
		0,
		NONE,
		NONE
	};
	static long const destblend_table[NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS + 1]=
	{
		D3DBLEND_INVSRCALPHA,
		D3DBLEND_ZERO,
		D3DBLEND_SRCCOLOR,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		D3DBLEND_ONE,
		D3DBLEND_INVSRCALPHA,
		0,
		0,
		NONE,
		NONE
	};
	static long const blendop_table[NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS + 1]=
	{
		D3DBLENDOP_ADD,
		D3DBLENDOP_ADD,
		D3DBLENDOP_ADD,
		D3DBLENDOP_ADD,
		D3DBLENDOP_REVSUBTRACT,
		D3DBLENDOP_MIN,
		D3DBLENDOP_MAX,
		D3DBLENDOP_ADD,
		D3DBLENDOP_ADD,
		D3DBLENDOP_ADD,
		NONE,
		NONE
	};
	bool success= true;

	match_assert(THIS_FILE, 3827, framebuffer_blend_function>=0 && framebuffer_blend_function<NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS);
	match_assert(THIS_FILE, 3828, srcblend_table[NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS]==NONE);
	match_assert(THIS_FILE, 3829, destblend_table[NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS]==NONE);
	match_assert(THIS_FILE, 3830, blendop_table[NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS]==NONE);
	rasterizer_submit_renderstate(D3DRS_ALPHABLENDENABLE, framebuffer_blend_function != _shader_framebuffer_blend_function_none);
	if (framebuffer_blend_function != _shader_framebuffer_blend_function_none)
	{
		rasterizer_submit_renderstate(D3DRS_SRCBLEND, srcblend_table[framebuffer_blend_function]);
		rasterizer_submit_renderstate(D3DRS_DESTBLEND, destblend_table[framebuffer_blend_function]);
		rasterizer_submit_renderstate(D3DRS_BLENDOP, blendop_table[framebuffer_blend_function]);
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_framebuffer_blend_function failed");
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_texture_bitmap_data failed");
	}
}

void rasterizer_get_texture_resolution(long stage_index, long *resolution_x, long *resolution_y)
{
	match_assert(THIS_FILE, 3858, stage_index>=0 && stage_index<k_max_texture_stages);
	match_assert(THIS_FILE, 3859, resolution_x);
	match_assert(THIS_FILE, 3860, resolution_y);
	*resolution_x= rasterizer_globals.texture_widths[stage_index];
	*resolution_y= rasterizer_globals.texture_heights[stage_index];
}

void rasterizer_set_texture_resolution(long stage_index, long resolution_x, long resolution_y)
{
	match_assert(THIS_FILE, 3873, stage_index>=0 && stage_index<k_max_texture_stages);
	rasterizer_globals.texture_widths[stage_index]= resolution_x;
	rasterizer_globals.texture_heights[stage_index]= resolution_y;
}

bool rasterizer_set_texture_bitmap_data(short stage, bitmap_data const *bitmap, real lod_bias)
{
	bool success= true;

	match_assert(THIS_FILE, 3888, stage>=0 && stage<k_max_texture_stages);
	if (bitmap)
	{
		void *hardware_format= texture_cache_bitmap_load((bitmap_data *)bitmap, lod_bias);

		((bitmap_data *)bitmap)->frame_indices.last_used= rasterizer_globals.frame_index;
		rasterizer_submit_texture(stage, (IDirect3DBaseTexture9 *)hardware_format);
		rasterizer_set_texture_resolution(stage, bitmap->width, bitmap->height);
	}
	else
	{
		match_vwarn(THIS_FILE, 3901, false, "### NULL texture in rasterizer_set_texture_bitmap_data");
		error(_error_silent, "### ERROR direct texture not found (stage=%d)", stage);
	}

	return success;
}

bool rasterizer_set_texture_direct(short stage, long bitmap_group_index, short bitmap_index, real lod_bias)
{
	bool success= true;
	bool texture_found= false;

	match_assert(THIS_FILE, 3917, stage>=0 && stage<k_max_texture_stages);
	if (bitmap_group_index == NONE)
	{
		bitmap_index= 0;
		bitmap_group_index= global_rasterizer_data->default_textures[_bitmap_type_2d].index;
	}
	if (bitmap_group_index != NONE)
	{
		bitmap_group const *group= bitmap_group_get(bitmap_group_index);

		_mm_prefetch((char const *)rasterizer_globals.texture_widths, _MM_HINT_T0);
		if (bitmap_index < 0 || bitmap_index >= group->bitmaps.count)
		{
			bitmap_index= 0;
			bitmap_group_index= global_rasterizer_data->default_textures[_bitmap_type_2d].index;
			group= bitmap_group_get(bitmap_group_index);
		}
		if (group && group->bitmaps.count > 0)
		{
			bitmap_data *bitmap= bitmap_group_try_and_get_bitmap(bitmap_group_index, bitmap_index);

			if (bitmap)
			{
				void *hardware_format= texture_cache_bitmap_load(bitmap, lod_bias);

				bitmap->frame_indices.last_used= rasterizer_globals.frame_index;
				rasterizer_submit_texture(stage, (IDirect3DBaseTexture9 *)hardware_format);
				match_assert(THIS_FILE, 3953, stage>=0 && stage<k_max_texture_stages);
				rasterizer_globals.texture_widths[stage]= bitmap->width;
				rasterizer_globals.texture_heights[stage]= bitmap->height;
				texture_found= true;
			}
		}
	}
	if (!texture_found)
	{
		error(_error_silent, "### ERROR direct texture not found (stage=%d)", stage);
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_texture_direct failed");
	}

	return texture_found;
}

bool rasterizer_set_texture_direct_non_blocking(short stage, long bitmap_group_index, short bitmap_index)
{
	bool success= true;
	bool texture_found= false;
	bool would_block= false;

	match_assert(THIS_FILE, 3991, stage>=0 && stage<k_max_texture_stages);
	if (bitmap_group_index != NONE)
	{
		bitmap_group const *group= bitmap_group_get(bitmap_group_index);

		if (group->bitmaps.count > 0)
		{
			bitmap_data *bitmap= bitmap_group_try_and_get_bitmap(bitmap_group_index, (short)(bitmap_index % group->bitmaps.count));

			if (bitmap)
			{
				texture_found= true;
				if (texture_cache_bitmap_precache(bitmap, 0.0f))
				{
					rasterizer_set_texture_bitmap_data(stage, bitmap, 0.0f);
				}
				else
				{
					would_block= true;
				}
			}
		}
	}
	if (!texture_found)
	{
		match_vwarn(THIS_FILE, 4023, false, "### no texture in rasterizer_set_texture_direct_non_blocking");
		error(_error_silent, "### ERROR direct texture not found (stage=%d)", stage);
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_texture_direct failed");
	}

	return would_block;
}

void rasterizer_set_texture(short stage, e_bitmap_type type, e_bitmap_usage usage, long bitmap_group_index, short bitmap_index, real lod_bias)
{
	bool success= true;
	bool texture_found= false;

	match_assert(THIS_FILE, 4046, stage>=0 && stage<k_max_texture_stages);
	match_assert(THIS_FILE, 4047, type>=0 && type<k_bitmap_type_count);
	match_assert(THIS_FILE, 4048, usage>=0 && usage<k_bitmap_usage_count);
	if ((rasterizer_debug_options.bump_mapping || usage != _bitmap_usage_vector) && bitmap_group_index != NONE)
	{
		bitmap_group const *group= bitmap_group_get(bitmap_group_index);

		if (group->bitmaps.count > 0)
		{
			bitmap_data *bitmap= bitmap_group_try_and_get_bitmap(bitmap_group_index, (short)(bitmap_index % group->bitmaps.count));

			if (bitmap)
			{
				if (bitmap->type == type)
				{
					rasterizer_set_texture_bitmap_data(stage, bitmap, lod_bias);
					texture_found= true;
				}
				else
				{
					error(_error_silent, "### ERROR incompatible bitmap type in shader got %s expected %s", bitmap_type_get_string(bitmap->type), bitmap_type_get_string(type));
				}
			}
		}
	}
	if (!texture_found)
	{
		long default_bitmap_group_index= global_rasterizer_data->default_textures[type].index;

		if (default_bitmap_group_index != NONE)
		{
			bitmap_data *bitmap= bitmap_group_try_and_get_bitmap(default_bitmap_group_index, (short)usage);

			if (bitmap)
			{
				rasterizer_set_texture_bitmap_data(stage, bitmap, lod_bias);
				texture_found= true;
			}
		}
		if (!texture_found)
		{
			match_vwarn(THIS_FILE, 4099, false, "### no texture in rasterizer_set_texture");
			error(_error_silent, "### ERROR default texture not found (stage=%d, type=%d, usage=%d)", stage, type, usage);
		}
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_texture failed");
	}
}

bool rasterizer_set_texture_non_blocking(short stage, e_bitmap_type type, e_bitmap_usage usage, long bitmap_group_index, short bitmap_index)
{
	bool success= true;
	bool texture_found= false;
	bool would_block= false;

	match_assert(THIS_FILE, 4124, stage>=0 && stage<k_max_texture_stages);
	match_assert(THIS_FILE, 4125, type>=0 && type<k_bitmap_type_count);
	match_assert(THIS_FILE, 4126, usage>=0 && usage<k_bitmap_usage_count);
	if ((rasterizer_debug_options.bump_mapping || usage != _bitmap_usage_vector) && bitmap_group_index != NONE)
	{
		bitmap_group const *group= bitmap_group_get(bitmap_group_index);

		if (group->bitmaps.count > 0)
		{
			bitmap_data *bitmap= bitmap_group_try_and_get_bitmap(bitmap_group_index, (short)(bitmap_index % group->bitmaps.count));

			if (texture_cache_bitmap_precache(bitmap, 0.0f))
			{
				if (bitmap->type == type)
				{
					if (bitmap)
					{
						rasterizer_set_texture_bitmap_data(stage, bitmap, 0.0f);
						texture_found= true;
						last_texture_width= bitmap->width;
						last_texture_height= bitmap->height;
					}
				}
				else
				{
					error(_error_silent, "### ERROR incompatible bitmap type in shader got %s expected %s", bitmap_type_get_string(bitmap->type), bitmap_type_get_string(type));
				}
			}
			else
			{
				would_block= true;
				texture_found= true;
			}
		}
	}
	if (!texture_found)
	{
		long default_bitmap_group_index= global_rasterizer_data->default_textures[type].index;

		if (default_bitmap_group_index != NONE)
		{
			bitmap_data *bitmap= bitmap_group_try_and_get_bitmap(default_bitmap_group_index, (short)usage);

			if (bitmap)
			{
				rasterizer_set_texture_bitmap_data(stage, bitmap, 0.0f);
				texture_found= true;
				last_texture_width= bitmap->width;
				last_texture_height= bitmap->height;
			}
		}
		if (!texture_found)
		{
			match_vwarn(THIS_FILE, 4192, false, "### no texture in rasterizer_set_texture_non_blocking");
			error(_error_silent, "### ERROR default texture not found (stage=%d, type=%d, usage=%d)", stage, type, usage);
		}
	}
	if (!success)
	{
		error(_error_silent, "### ERROR rasterizer_set_texture_non_blocking failed");
	}

	return would_block;
}

static bool rasterizer_dump_surface_to_bmp_file_safe(IDirect3DSurface9 *surface, char const *file_name) { return 0; }
static bool rasterizer_primary_targets_initialize(void) { return 0; }
static bool rasterizer_secondary_targets_initialize(void) { return 0; }
static void rasterizer_primary_targets_dispose(void) {}
static void rasterizer_secondary_targets_dispose(void) {}
