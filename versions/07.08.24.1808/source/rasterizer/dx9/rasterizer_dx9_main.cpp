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
#include "rasterizer/rasterizer_stipple.h"
#include "rasterizer/rasterizer_text.h"
#include "rasterizer/rasterizer_transparent_geometry.h"
#include "rasterizer/rasterizer_vertex_definitions.h"
#include "rasterizer/xbox/rasterizer_xbox_bitmaps.h"
#include "rasterizer/xbox/rasterizer_xbox_debug.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include "rasterizer/xbox/rasterizer_xbox_porn_dof.h"
#include "rasterizer/xbox/rasterizer_xbox_screen_effect.h"
#include "rasterizer/xbox/rasterizer_xbox_targets.h"
#include "rasterizer/xbox/rasterizer_xbox_vertex_shaders_initialize.h"
#include "render/render.h"
#include "render/render_cameras.h"
#include "render/render_layers.h"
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
	RASTERIZER_MAXIMUM_TEXTURE_STAGES = 4,
	NUMBER_OF_RASTERIZER_BUFFER_USAGES = 3
};

/* The flags of the command line that this file asks for. What they are called is not in the program; these names are after their effect. */
enum
{
	_shell_command_line_flag_windowed = 0,
	_shell_command_line_flag_d3d9_ex = 3,
	_shell_command_line_flag_software_vertex_processing = 4,
	_shell_command_line_flag_no_vertical_sync = 5,
	_shell_command_line_flag_adapter = 22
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
long shell_command_line_flag_get_value(e_shell_command_line_flag flag);
long rasterizer_settings_get_aspect_ratio(void);
long rasterizer_settings_get_render_quality(void);
long rasterizer_settings_get_refresh_rate(void);
void rasterizer_settings_set_display_mode(long const *display_mode);
void rasterizer_settings_initialize(bool restore);
void render_set_quality(long quality);
void rasterizer_vertex_shaders_reset(void);
void rasterizer_weather_shaders_initialize(void);
void rasterizer_widgets_initialize(void);
void rasterizer_text_shaders_initialize(void);
void rasterizer_dynavobgeom_initialize(void);
void rasterizer_submit_initialize(void);
void texture_cache_get_created_textures(bitmap_data ***textures, unsigned long *count);
void rasterizer_loading_wait_for_frame(void);
bool rasterizer_loading_screen_active(void);
bool rasterizer_loading_in_loading_thread(void);
void rasterizer_targets_dispose(void);
void rasterizer_occlusion_device_lost(void);
void rasterizer_occlusion_device_reset(void);
bool rasterizer_text_uses_system_font(void);

bool rasterizer_get_video_support(void);
bool rasterizer_is_windowed(void);
DWORD rasterizer_get_window_style(long display_mode, DWORD *extended_style);
void rasterizer_set_display_size(long width, long height);
HRESULT rasterizer_get_adapter_memory_size(long *megabytes);
static bool rasterizer_initialize_private(void);
static HWND rasterizer_window_initialize(void);
UINT rasterizer_get_adapter_index(void);
static bool rasterizer_device_initialize(rasterizer_device_parameters const *parameters, bool reset);
static int __cdecl compare_textures_by_last_use(void const *a, void const *b);
static long d3d_format_get_bits_per_pixel(D3DFORMAT format);
bool rasterizer_enable_texture_usage_report(bool enable);
static void rasterizer_report_texture_usage(void);
static void rasterizer_preload_shaders_initialize(void);
static void rasterizer_preload_shaders_dispose(void);
static void rasterizer_preload_textures_end(void);
void rasterizer_preload_created_textures(void);
static unsigned long rasterizer_preload_textures(bitmap_data *const *textures, unsigned long texture_count, long maximum_bytes, long *running_byte_total);
void rasterizer_preload_texture_later(bitmap_data *bitmap);
static void rasterizer_preload_queued_textures(void);
void rasterizer_preload_textures_for_time(unsigned long milliseconds);
bool rasterizer_recreate_device(bool reset);
static void rasterizer_setup_window(rasterizer_window_begin_parameters const *parameters);
void rasterizer_window_get_fog(s_render_fog *fog);
void rasterizer_window_set_fog(s_render_fog const *fog);
static void rasterizer_get_bloom_values(real *brightness, real *overbright);
static void rasterizer_display_dirty_message(void);
static bool rasterizer_restore_display_settings(DWORD flags);
static bool rasterizer_primary_targets_initialize(void);
static bool rasterizer_secondary_targets_initialize(void);
static void rasterizer_primary_targets_dispose(void);
static void rasterizer_secondary_targets_dispose(void);
void rasterizer_set_window_vertex_shader_constants(void);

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

/* What the program found out about the machine; who sets them is not known. */
extern long g_hardware_vertex_processing;
extern unsigned long g_video_memory_size;
extern long g_vertical_sync;
extern long g_render_low_quality;

static DWORD const *texture_usage_flags;
static D3DPOOL const *texture_usage_pools;
static DWORD const *buffer_usage_flags;
static D3DPOOL const *buffer_usage_pools;
bool g_rasterizer_reports_shader_errors;
static bool g_report_texture_usage;
bool g_rasterizer_stencil_in_use;
s_rasterizer_bloom_globals *rasterizer_bloom_globals;
IDirect3D9Ex *global_d3d_object;
IDirect3DDevice9 *global_d3d_device;
D3DCAPS9 global_d3d_caps;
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
void rasterizer_set_display_size(long width, long height)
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
	render_set_quality(rasterizer_settings_get_render_quality());

	long aspect_ratio= rasterizer_settings_get_aspect_ratio();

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

void rasterizer_initialize(void)
{
	rasterizer_initialize_private();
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
				g_hardware_vertex_processing= false;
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

UINT rasterizer_get_adapter_index(void)
{
	UINT adapter_index= D3DADAPTER_DEFAULT;

	if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_adapter))
	{
		UINT requested_adapter_index= shell_command_line_flag_get_value((e_shell_command_line_flag)_shell_command_line_flag_adapter);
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
	UINT adapter_index= rasterizer_get_adapter_index();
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
	if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_no_vertical_sync) || g_render_low_quality || !g_vertical_sync)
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
				RASTERIZER_DX9_CALL_NAMED("CreateDeviceEx", global_d3d_object->CreateDeviceEx(adapter_index, D3DDEVTYPE_HAL, window_globals.hWnd, (g_hardware_vertex_processing ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_MULTITHREADED | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_FPU_PRESERVE, &d3d_present_parameters, fs_disp_mode, &temp_d3d_device));
			}
			else
			{
				RASTERIZER_DX9_CALL_NAMED("CreateDeviceEx", global_d3d_object->CreateDeviceEx(adapter_index, D3DDEVTYPE_HAL, window_globals.hWnd, (g_hardware_vertex_processing ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_MULTITHREADED | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_FPU_PRESERVE, &d3d_present_parameters, NULL, &temp_d3d_device));
			}
			global_d3d_device= temp_d3d_device;
		}
		else
		{
			RASTERIZER_DX9_CALL_NAMED("CreateDevice", global_d3d_object->CreateDevice(adapter_index, D3DDEVTYPE_HAL, window_globals.hWnd, (g_hardware_vertex_processing ? D3DCREATE_HARDWARE_VERTEXPROCESSING : D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_MULTITHREADED | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_FPU_PRESERVE, &d3d_present_parameters, &global_d3d_device));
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

static int __cdecl compare_textures_by_last_use(void const *a, void const *b) { return 0; }
static long d3d_format_get_bits_per_pixel(D3DFORMAT format) { return 0; }
static void rasterizer_report_texture_usage(void) {}
static void rasterizer_preload_shaders_initialize(void) {}
static void rasterizer_preload_shaders_dispose(void) {}
static void rasterizer_preload_textures_end(void) {}
static unsigned long rasterizer_preload_textures(bitmap_data *const *textures, unsigned long texture_count, long maximum_bytes, long *running_byte_total) { return 0; }
static void rasterizer_preload_queued_textures(void) {}
static void rasterizer_setup_window(rasterizer_window_begin_parameters const *parameters) {}
static void rasterizer_get_bloom_values(real *brightness, real *overbright) {}
static void rasterizer_display_dirty_message(void) {}
static bool rasterizer_restore_display_settings(DWORD flags) { return 0; }
static bool rasterizer_primary_targets_initialize(void) { return 0; }
static bool rasterizer_secondary_targets_initialize(void) { return 0; }
static void rasterizer_primary_targets_dispose(void) {}
static void rasterizer_secondary_targets_dispose(void) {}
