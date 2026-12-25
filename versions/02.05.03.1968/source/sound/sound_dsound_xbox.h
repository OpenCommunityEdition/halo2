#ifndef __SOUND_DSOUND_XBOX_H__
#define __SOUND_DSOUND_XBOX_H__
#pragma once

/* ---------- headers */

#include <xtl.h>
#include "cseries/cseries.h"

/* ---------- constants */

/* the flags of dsound_xbox_allocate_effect_voice */
enum
{
	_effect_voice_3d_bit = 0,
	_effect_voice_accumulate_bit
};

/* ---------- macros */

#ifndef DEBUG
#define platform_sound_debug_sound_cache(debugger) ((void)0)
#endif

/* ---------- forward declarations */

enum _DSP_IMAGE_halofx_FX_INDICES;
enum e_dsound_mixbin;
enum e_map_memory_configuration;
enum e_sound_sample_rate;
struct IDirectSound;
class c_sound_cache_debugger;
struct platform_sound_listener_properties;
struct s_platform_sound_global_effect_submit_parameters;
struct s_platform_sound_low_frequency_output_definition;
struct s_platform_sound_playback_submit_parameters;
struct s_platform_sound_source_properties;
struct s_platform_sound_status;
struct s_platform_sound_voice_update_definition;
struct s_sound_global_environment_parameters;
struct s_sound_global_mix_configuration;
struct s_sound_permutation_chunk;
struct sound_preferences;
struct s_sound_surround_mix_definition;
struct sound_environment;

/* ---------- prototypes */

struct s_platform_sound_voice_properties;
struct sound_permutation;

void interrupt_time_error(long *result, char const *string);
bool platform_sound_initialize(sound_preferences const *preferences);
void platform_sound_dispose(void);
void platform_sound_begin_scene(void);
void platform_sound_end_scene(void);
void platform_sound_flush(void);
void platform_sound_get_status(s_platform_sound_status *out_platform_status);
void platform_sound_synch_playback(long hardware_synch_id);
void platform_sound_set_global_doppler_factor(real doppler_factor);
void platform_sound_source_queue_sound(short source_index, sound_permutation const *sound);
bool platform_sound_source_verify_sounds(short source_index, sound_permutation const *sound, sound_permutation const *queued_sound);
void platform_sound_source_stop(short source_index);
short platform_sound_source_get_state(short source_index);
void platform_sound_source_initialize_properties(short, s_platform_sound_source_properties const *);
void platform_sound_source_update_properties(short, s_platform_sound_source_properties const *, bool);
void platform_sound_listener_set_properties(platform_sound_listener_properties const *properties);
bool platform_sound_voice_is_idle_async(short voice_index);
void platform_sound_voice_initialize_properties(short, s_platform_sound_voice_properties const *);
void dsound_error_internal(long error_code, char *format);
void platform_sound_debug_render(void);
IDirectSound *dsound_get(void);

#ifdef DEBUG
void platform_sound_debug_sound_cache(c_sound_cache_debugger *debugger);
#endif

/* ---------- globals */

extern bool g_platform_sound_debug_sound_environment;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct _DSEFFECTIMAGEDESC;
struct sound_location;

_DSEFFECTIMAGEDESC *dsound_xbox_get_effect_image(void);
bool dsound_paused(void);
void platform_sound_set_pause(bool);
unsigned long dsound_frequency_from_pitch(long samples_per_second, real pitch);
void platform_sound_voice_set_location(short, bool, sound_location const *, real, real, bool);
long dsound_angle_from_angle(real angle);
real log10(real);

#endif // __SOUND_DSOUND_XBOX_H__
