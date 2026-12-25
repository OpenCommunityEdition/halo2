#ifndef __SOUND_DSOUND_XBOX_H__
#define __SOUND_DSOUND_XBOX_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct _DSEFFECTIMAGEDESC;
struct platform_sound_listener_properties;
struct s_platform_sound_source_properties;
struct s_platform_sound_status;
struct s_platform_sound_voice_properties;
struct sound_location;
struct sound_permutation;
struct IDirectSound;
struct sound_preferences;

/* ---------- prototypes */

void interrupt_time_error(long *result, char const *string);
_DSEFFECTIMAGEDESC *dsound_xbox_get_effect_image(void);
void *dsound_get(void);
bool dsound_paused(void);
bool platform_sound_initialize(sound_preferences const *preferences);
void platform_sound_dispose(void);
void platform_sound_begin_scene(void);
void platform_sound_end_scene(void);
void platform_sound_flush(void);
void platform_sound_set_pause(bool paused);
void platform_sound_get_status(s_platform_sound_status *out_platform_status);
void platform_sound_synch_playback(long hardware_synch_id);
void platform_sound_set_global_doppler_factor(real doppler_factor);
void platform_sound_source_queue_sound(short source_index, sound_permutation const *sound);
bool platform_sound_source_verify_sounds(short source_index, sound_permutation const *sound, sound_permutation const *queued_sound);
void platform_sound_source_stop(short source_index);
short platform_sound_source_get_state(short source_index);
void platform_sound_source_initialize_properties(short source_index, s_platform_sound_source_properties const *source_properties);
void platform_sound_source_update_properties(short source_index, s_platform_sound_source_properties const *source_properties, bool gain_only);
void platform_sound_listener_set_properties(platform_sound_listener_properties const *properties);
bool platform_sound_voice_is_idle_async(short voice_index);
void platform_sound_voice_set_location(short voice_index, bool spatialized, sound_location const *location, real obstruction, real occlusion, bool underwater);
void platform_sound_voice_initialize_properties(short voice_index, s_platform_sound_voice_properties const *voice_properties);
void dsound_error_internal(long error_code, char *format);
void platform_sound_debug_render(void);

/* ---------- globals */

extern long interrupt_result;

#endif // __SOUND_DSOUND_XBOX_H__
