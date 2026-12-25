/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/profile.h"
#include "math/color_math.h"
#include "rasterizer/rasterizer_profile.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include <xtl.h>
#include <d3d8perf.h>

/* ---------- constants */

enum
{
	k_rasterizer_profile_count_old = 60,
	k_rasterizer_profile_maximum_concurrent_frames = 4,
	k_rasterizer_profile_meter_count = 20,
	k_rasterizer_profile_meter_element_count = 4,
	k_rasterizer_profile_maximum_markers = 4096,
	k_rasterizer_profile_maximum_visibility_tests = 2048,
	k_rasterizer_profile_maximum_stalls = 128,
	k_rasterizer_profile_maximum_pushbuffer_leak = 512
};

enum
{
	_rasterizer_profile_marker_gpu_time = 0,
	_rasterizer_profile_marker_gpu_shader_time,
	_rasterizer_profile_marker_wait = 4
};

/* The order of rasterizer_profile_stall_descriptions. An object lock stalls as its e_rasterizer_lock plus one. */
enum
{
	_rasterizer_profile_stall_unknown = 0,
	_rasterizer_profile_stall_object_unknown,
	_rasterizer_profile_stall_texture,
	_rasterizer_profile_stall_vertex_buffer,
	_rasterizer_profile_stall_detail_object,
	_rasterizer_profile_stall_decal_update,
	_rasterizer_profile_stall_decal_vertices,
	_rasterizer_profile_stall_bink,
	_rasterizer_profile_stall_ui,
	_rasterizer_profile_stall_cinema,
	_rasterizer_profile_stall_koth,
	_rasterizer_profile_stall_hud,
	_rasterizer_profile_stall_flag,
	_rasterizer_profile_stall_lightning,
	_rasterizer_profile_stall_debug,
	_rasterizer_profile_stall_text,
	_rasterizer_profile_stall_contrail,
	_rasterizer_profile_stall_sprite,
	_rasterizer_profile_stall_bsp,
	_rasterizer_profile_stall_pushbuffer,
	_rasterizer_profile_stall_present,
	_rasterizer_profile_stall_block_until_idle,
	_rasterizer_profile_stall_block_until_vertical_blank,
	_rasterizer_profile_stall_block_on_fence,
	_rasterizer_profile_stall_cpu,
	_rasterizer_profile_stall_occlusion_test
};

/* ---------- types */

struct s_rasterizer_profile_stalls
{
	long count;
	long stall_types[k_rasterizer_profile_maximum_stalls];
	__int64 stall_cycles[k_rasterizer_profile_maximum_stalls];
};

/* the volatile members are written by the callbacks of the push buffer, in an interrupt */
struct s_rasterizer_profile_globals
{
	long mode;
	long artist_mode;
	long disable_count;
	long frame_index;
	long query_frame_index;
	real cycles_to_milliseconds;
	volatile long error_flags;
	volatile long error_marker;
	volatile long error_marker_type;
	volatile long error_maximum_index;
	bool visibility_test_markers;
	long visibility_test_marker[k_rasterizer_profile_maximum_visibility_tests];
	char visibility_test_marker_type[k_rasterizer_profile_maximum_visibility_tests];
	long visibility_test_read_index;
	long visibility_test_write_index;
	long visibility_test_pending[BIT_VECTOR_SIZE_IN_LONGS(k_rasterizer_profile_maximum_visibility_tests)];
	long current_profile;
	long profile_depth;
	long profiles_excluded[BIT_VECTOR_SIZE_IN_LONGS(k_rasterizer_profile_count)];
	volatile __int64 marker_begin_cycles[k_rasterizer_profile_maximum_concurrent_frames][k_rasterizer_profile_maximum_markers];
	volatile __int64 marker_total_cycles[k_rasterizer_profile_maximum_concurrent_frames][k_rasterizer_profile_maximum_markers];
	volatile long marker_count[k_rasterizer_profile_maximum_concurrent_frames][k_rasterizer_profile_maximum_markers];
	volatile long marker_pending[k_rasterizer_profile_maximum_concurrent_frames][k_rasterizer_profile_maximum_markers];
	bool shaders_dirty;
	long current_shader;
	long shader_count;
	byte unknown62954[0xC00C]; /* 0x62954 */
	__int64 pushbuffer_usage[k_rasterizer_profile_maximum_concurrent_frames][k_rasterizer_profile_count_old];
	__int64 pushbuffer_begin[k_rasterizer_profile_maximum_concurrent_frames][k_rasterizer_profile_count_old];
	__int64 pushbuffer_last;
	long lock_type;
	rasterizer_vertex_buffer const *lock_vertex_buffer;
	long lock_offset;
	long lock_size;
	void const *lock_hardware_address;
	long stall_threshold;
	bool stall_exists[k_rasterizer_profile_stall_count];
	s_rasterizer_profile_stalls stalls[k_rasterizer_profile_maximum_concurrent_frames];
	volatile bool wait_in_progress;
	volatile __int64 wait_begin_cycles;
	volatile unsigned long wait_flags;
	real meter_values[k_rasterizer_profile_meter_count];
	long shader_change_count;
};

struct s_rasterizer_profile_stall_spin_globals
{
	byte unknown0[0x68]; /* 0x00 */
	long stall_type;
	__int64 begin_cycles;
};

/* ---------- prototypes */

void rasterizer_profile_stall_spin_begin(long stall_type);
void rasterizer_profile_stall_spin_end(void);
real_rgb_color const *rasterizer_profile_get_stall_color(long stall_type);
void rasterizer_profile_warning(bool condition, long marker, char const *message); // static, not matched yet
void rasterizer_profile_record_stall(long stall_type, __int64 cycles); // static, not matched yet
static __int64 rasterizer_profile_get_time_in_cycles(void);
void rasterizer_profile_time_marker_execute(long marker, long marker_type, __int64 timer); // static, not matched yet
void __cdecl rasterizer_profile_callback_function_gpu_time(unsigned long context);
void __cdecl rasterizer_profile_callback_function_gpu_shader_time(unsigned long context);

/* ---------- globals */

static s_rasterizer_profile_stall_spin_globals rasterizer_profile_stall_spin_globals;
static s_rasterizer_profile_globals rasterizer_profile_globals;

/* ---------- code */

void rasterizer_profile_dispose(void)
{
}

void rasterizer_profile_shaders_include(char const *name);

void rasterizer_profile_shaders_include_all_except(char const *name)
{
	rasterizer_profile_shaders_exclude_all();
	rasterizer_profile_shaders_include(name);
}

void rasterizer_profile_shaders_exclude_all(void);

void rasterizer_profile_shaders_exclude_all_except(char const *name)
{
	rasterizer_profile_shaders_exclude_all();
	rasterizer_profile_shaders_include(name);
}

void rasterizer_profile_lock_begin(long lock_type)
{
	rasterizer_profile_warning(rasterizer_profile_globals.lock_type == _rasterizer_lock_unknown, NONE, "rasterizer profile lock error");
	rasterizer_profile_globals.lock_type = lock_type;
}

void rasterizer_profile_lock_end(void)
{
	rasterizer_profile_warning(rasterizer_profile_globals.lock_type != _rasterizer_lock_unknown, NONE, "rasterizer profile lock error");
	rasterizer_profile_globals.lock_type = _rasterizer_lock_unknown;
}

void rasterizer_profile_vertex_buffer_lock_begin(rasterizer_vertex_buffer const *vertex_buffer, long offset, long size)
{
	rasterizer_profile_lock_begin(_rasterizer_lock_vertex_buffer);
	rasterizer_profile_globals.lock_vertex_buffer = vertex_buffer;
	rasterizer_profile_globals.lock_offset = offset;
	rasterizer_profile_globals.lock_size = size;
	rasterizer_profile_globals.lock_hardware_address = NULL;
}

void rasterizer_profile_vertex_buffer_locked_hardware_address(rasterizer_vertex_buffer const *vertex_buffer, void const *hardware_address)
{
	rasterizer_profile_warning(rasterizer_profile_globals.lock_type == _rasterizer_lock_vertex_buffer, NONE, "rasterizer profile error");
	rasterizer_profile_warning(rasterizer_profile_globals.lock_vertex_buffer == vertex_buffer, NONE, "rasterizer profile error");
	rasterizer_profile_globals.lock_hardware_address = hardware_address;
}

void rasterizer_profile_vertex_buffer_lock_end(rasterizer_vertex_buffer const *vertex_buffer)
{
	rasterizer_profile_warning(rasterizer_profile_globals.lock_type == _rasterizer_lock_vertex_buffer, NONE, "rasterizer profile error");
	rasterizer_profile_warning(rasterizer_profile_globals.lock_vertex_buffer == vertex_buffer, NONE, "rasterizer profile error");
	rasterizer_profile_lock_end();
	rasterizer_profile_globals.lock_vertex_buffer = NULL;
	rasterizer_profile_globals.lock_offset = 0;
	rasterizer_profile_globals.lock_size = 0;
	rasterizer_profile_globals.lock_hardware_address = NULL;
}

void rasterizer_profile_stall_spin_begin(long stall_type)
{
	rasterizer_profile_stall_spin_globals.stall_type = stall_type;
	rasterizer_profile_stall_spin_globals.begin_cycles = rasterizer_profile_get_time_in_cycles();
}

void rasterizer_profile_stall_spin_end(void)
{
	__int64 spin_cycles = rasterizer_profile_get_time_in_cycles() - rasterizer_profile_stall_spin_globals.begin_cycles;

	if (spin_cycles > rasterizer_profile_globals.stall_threshold)
	{
		rasterizer_profile_record_stall(rasterizer_profile_stall_spin_globals.stall_type, spin_cycles);
	}
}

real_rgb_color const *rasterizer_profile_get_stall_color(long stall_type)
{
	real_rgb_color const *color = NULL;

	switch (stall_type)
	{
	case _rasterizer_profile_stall_unknown:
	case _rasterizer_profile_stall_object_unknown:
	case _rasterizer_profile_stall_texture:
	case _rasterizer_profile_stall_vertex_buffer:
	case _rasterizer_profile_stall_detail_object:
	case _rasterizer_profile_stall_decal_update:
	case _rasterizer_profile_stall_decal_vertices:
	case _rasterizer_profile_stall_bink:
	case _rasterizer_profile_stall_ui:
	case _rasterizer_profile_stall_cinema:
	case _rasterizer_profile_stall_koth:
	case _rasterizer_profile_stall_hud:
	case _rasterizer_profile_stall_flag:
	case _rasterizer_profile_stall_lightning:
	case _rasterizer_profile_stall_debug:
	case _rasterizer_profile_stall_text:
	case _rasterizer_profile_stall_contrail:
	case _rasterizer_profile_stall_sprite:
		color = &global_real_argb_yellow->rgb;
		break;
	case _rasterizer_profile_stall_pushbuffer:
		color = &global_real_argb_blue->rgb;
		break;
	case _rasterizer_profile_stall_present:
		color = &global_real_argb_green->rgb;
		break;
	case _rasterizer_profile_stall_occlusion_test:
		color = &global_real_argb_pink->rgb;
		break;
	default:
		color = &global_real_argb_white->rgb;
		break;
	}

	return color;
}

static __int64 rasterizer_profile_get_time_in_cycles(void)
{
	__int64 cycles = 0;

	cycles = RDTSC();

	return cycles;
}

void __cdecl rasterizer_profile_callback_function_gpu_time(unsigned long context) // static, but nothing calls it yet
{
	long const marker_type = _rasterizer_profile_marker_gpu_time;
	__int64 timestamp = rasterizer_profile_get_time_in_cycles();

	rasterizer_profile_time_marker_execute(context, marker_type, timestamp);
}

void __cdecl rasterizer_profile_callback_function_gpu_shader_time(unsigned long context) // static, but nothing calls it yet
{
	long const marker_type = _rasterizer_profile_marker_gpu_shader_time;
	__int64 timestamp = rasterizer_profile_get_time_in_cycles();

	rasterizer_profile_time_marker_execute(context, marker_type, timestamp);
}
