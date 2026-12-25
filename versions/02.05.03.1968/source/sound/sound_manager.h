#ifndef __SOUND_MANAGER_H__
#define __SOUND_MANAGER_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/static_arrays.h"
#include "sound/game_sound.h"
#include "sound/game_sound_definitions.h"
#include "sound/sound_math.h"
#include "sound/sound_playback_controller.h"

/* ---------- constants */

enum
{
	MAXIMUM_SOUND_SOURCES = 128,
	MAXIMUM_SOUND_VOICES = 64
};

enum e_sound_source_bit
{
	_sound_source_dont_obstruct_bit = 0,
	_sound_source_invalid_bit,
	_sound_source_overrides_minimum_distance_bit,
	_sound_source_overrides_maximum_distance_bit,
	_sound_source_overrides_inner_cone_angle_bit,
	_sound_source_overrides_outer_cone_angle_bit,
	_sound_source_overrides_outer_cone_gain_bit,
	_sound_source_dont_obstruct_with_objects_bit,
	_sound_source_radioize_hack_bit,
	_sound_source_invert_rolloff_bit,
	_sound_source_override_sound_class_disabled_bit,
	_sound_source_always_use_speakers_bit,
	_sound_source_unspatialized_cluster_valid_bit,
	k_number_of_sound_source_flags
};

enum e_sound_playback_bit
{
	_sound_playback_first_person_bit = 0,
	_sound_playback_3d_bit,
	_sound_playback_override_rolloff_bit = 2,
	_sound_playback_bypass_global_effects_bit = 3,
	_sound_playback_override_speaker_output_bit = 4,
	k_number_of_sound_playback_flags = 5
};

enum
{
	MAXIMUM_SOUND_CALLBACK_DATA = 48
};

enum e_sound_impulse_valid_bit
{
	_sound_impulse_playback_flags_valid_bit = 0,
	_sound_impulse_internal_flags_valid_bit,
	_sound_impulse_source_valid_bit,
	_sound_impulse_identifier_valid_bit,
	_sound_impulse_controller_valid_bit,
	_sound_impulse_tracking_valid_bit,
	_sound_impulse_override_voice_index_valid_bit,
	_sound_impulse_additional_gain_valid_bit,
	_sound_impulse_playback_designator_valid_bit,
	_sound_impulse_override_speaker_index_valid_bit,
	_sound_impulse_pitch_range_and_permutation_valid_bit
};

enum e_looping_sound_flag
{
	_looping_sound_use_alternate_bit = 0,
	_looping_sound_play_to_completion_bit,
	_looping_sound_dont_play_details_bit,
	_looping_sound_ignore_inaudible_fade_in_bit,
	_looping_sound_music_bit,
	k_number_of_looping_sound_flags
};

enum e_looping_sound_refresh_state
{
	_looping_sound_refresh_start = 0,
	_looping_sound_refresh_loop,
	_looping_sound_refresh_stop,
	NUMBER_OF_LOOPING_SOUND_REFRESH_STATES
};

enum e_sound_datum_flag_bits
{
	_sound_delayed_bit = 0,
	_sound_cached_bit,
	_sound_inaudible_bit,
	_sound_waiting_to_play_linked_permutations_bit,
	_sound_force_postponement_bit,
	_sound_stop_tracking_bit,
	_sound_finished_streaming_bit,
	_sound_fading_bit,
	_sound_calculated_transmission_bit,
	_sound_playing_bit,
	NUMBER_OF_SOUND_FLAGS
};

enum
{
	k_number_of_simultaneous_sound_environments = 2
};

enum e_sound_impulse_new_failure_reason
{
	_sound_impulse_no_failure = 0,
	_sound_impulse_skipped,
	_sound_impulse_promotion_suppressed,
	_sound_impulse_datum_new_failed,
	_sound_impulse_silent,
	_sound_impulse_unknown,
	k_number_of_sound_impulse_new_failure_reasons
};

enum e_sound_pause_state
{
	_sound_pause_state_pausing = 0,
	_sound_pause_state_resuming,
	_sound_pause_state_stopping
};

enum sound_event_fade_reason
{
	_sound_fade_in_audible_again = 0,
	_sound_fade_in_loop_start,
	_sound_fade_in_loop_component,
	_sound_fade_in_alternate_loop,
	_sound_fade_out_stopped,
	_sound_fade_out_loop_forced_stop,
	_sound_fade_out_loop_by_definition,
	_sound_fade_out_inaudible,
	_sound_fade_out_dialogue_game_over_to_player,
	_sound_fade_out_cleanup_all,
	_sound_fade_crossfade_to_more_appropriate_pitch,
	k_number_of_fade_reasons
};

/* ---------- forward declarations */

enum e_sound_class_ducker;
enum sound_event_stop_reason;
enum e_sound_volume_type;
struct location;
union real_argb_color;
struct real_decibel;
union real_point3d;
union real_vector3d;
struct s_cache_file_sound_permutation;
struct s_sound_channel_properties;
struct s_sound_global_environment_parameters;
struct s_sound_impulse_definition;
struct sound_listener;
struct sound_location;
struct s_sound_manager_environment;
struct s_sound_output_parameters;
struct s_sound_permutation_chunk;
struct sound_source;
struct sound_channel_datum;
struct sound_channel_summary;
struct sound_datum;

/* ---------- types */

struct sound_source
{
	c_flags<e_sound_source_bit, unsigned short, k_number_of_sound_source_flags> flags;
	c_enum<e_sound_volume_type, char, _sound_volume_sphere, k_number_of_sound_volume_types> volume_type;
	char spatialization_mode : 4;
	char default_spatialization_mode : 4;
	real scale;
	real_decibel gain_db;
	sound_location location;
	real cylinder_height;
	real override_minimum_distance;
	real override_maximum_distance;
	unsigned short quantized_override_inner_cone_angle;
	unsigned short quantized_override_outer_cone_angle;
	real_decibel override_outer_cone_gain_db;
};

struct sound_listener
{
	long leaf_index;
	short cluster_index;
	bool valid;
	bool underwater;
	real_matrix4x3 matrix;
	real_vector3d velocity;
};

struct s_sound_tracker
{
	bool (*track_proc)(long source_identifier, long definition_index, void const *track_data, sound_source *source);
	void (*notify_channel_proc)(long source_identifier, long definition_index, long sound_index, void *track_data);
	void (*notify_proc)(long source_identifier, void const *track_data, long definition_index, long pitch_range_index, s_cache_file_sound_permutation const *permutation, real playing_time);
	bool (*update_output_proc)(long source_identifier, long definition_index, void const *track_data, s_sound_output_parameters *output_parameters);
	void (*on_stop_proc)(long source_identifier, long sound_index, sound_event_stop_reason reason);
	void (*on_scripted_stop_proc)(long source_identifier, long sound_index);
	bool (*is_equivalent_track_data_proc)(void const *track_data0, void const *track_data1);
	bool (*identifiers_are_equivalent)(long source_identifier0, void const *track_data0, long source_identifier1, void const *track_data1);
};

struct s_sound_impulse_definition
{
	unsigned long valid_flags;
	unsigned long sound_playback_flags;
	unsigned long sound_internal_flags;
	sound_source source;
	long source_identifier;
	long controller_identifier;
	s_sound_tracker const *sound_tracker;
	byte track_data[MAXIMUM_SOUND_CALLBACK_DATA];
	short track_data_size;
	short override_voice_index;
	char override_speaker_index;
	real_decibel additional_gain_db;
	long playback_designator;
	short override_pitch_range_index;
	short override_permutation_index;
};

typedef c_flags<e_sound_datum_flag_bits, unsigned short, NUMBER_OF_SOUND_FLAGS> c_sound_datum_flags;

typedef c_flags<e_sound_playback_bit, byte, k_number_of_sound_playback_flags> c_sound_playback_flags;

struct s_sound_output_parameters
{
	unsigned long output_flags;
	real_decibel positional_gain_db;
	real_decibel first_person_gain_db;
	s_sound_stereo_mix_definition stereo_mix;
	real doppler_factor;
	real rolloff_factor;
	real_point3d local_position;
	c_static_array<real_decibel, k_number_of_positional_speakers> speaker_output_db;
};

struct s_sound_manager_reverb
{
	real interpolation_time;
	real reverb_gain;
	long sound_environment_index;
	s_sound_azimuth_image azimuth_image;
};

struct s_sound_manager_environment
{
	c_static_array<s_sound_manager_reverb, k_number_of_simultaneous_sound_environments> reverbs;
};

/* ---------- prototypes */

sound_channel_datum *channel_get(short index);
void sound_initialize(void);
void sound_dispose(void);
void sound_initialize_for_new_map(void);
void sound_dispose_from_old_map(void);
void sound_initialize_for_new_structure_bsp(void);
void sound_dispose_from_old_structure_bsp(void);
bool sound_is_active(void);
void sound_pause(bool paused);
void sound_update(void);
void sound_render(void);
unsigned long sound_render_time(void);
bool sound_permutation_available_to_start(s_sound_permutation_chunk *chunk);
void scripted_sound_predict(long definition_index);
void sound_stop_impulse(long sound_index);
void sound_stop_impulse_by_source_and_definition(long source_identifier, long definition_index);
void sound_manager_set_sound_environment(s_sound_manager_environment const *new_environment);
void sound_datum_lock(sound_datum *sound);
void sound_datum_unlock(sound_datum *sound);
bool sound_definition_is_playable(long definition_index);
bool sound_definition_is_valid(long definition_index);
void sound_start_fade(short mode, sound_event_fade_reason reason, real seconds, long fade_in_sound_index, long fade_out_sound_index);
real_decibel sound_manager_master_gain_db(short class_index);
void sound_stop(long sound_index, sound_event_stop_reason reason);
long source_audible(sound_source *source, real maximum_distance);
void sound_channel_summary_build(sound_channel_summary *summary, long sound_index);
void sound_set_playing_permutation(long, long, short, short);
short sound_find_like_channel(long sound_index, short *channel_indices, short channel_count);
// does not compile yet: void channel_queue_sound(short channel_index, sound_permutation *permutation);
void channel_initialize(short channel_index, s_sound_channel_properties const *channel_properties);
void channel_update_properties(short channel_index, s_sound_channel_properties const *channel_properties, bool gain_only);
short channel_get_state(short channel_index);
void sound_debug_render(void);
void sound_idle(void);
void sound_stop_all(void);

/* ---------- globals */

extern real sound_global_room_gain;
extern bool debug_sound_manager_channels;
extern bool debug_speaker_output_rms;
extern bool debug_speaker_output_peak;
extern bool debug_sound_reverb;
extern bool debug_sound_channels;
extern bool debug_looping_sound;
extern bool debug_sound;
extern bool debug_sound_sources;
extern bool loud_dialog_hack;
extern bool debug_sound_channel_overflow;
extern bool debug_sound_listeners;
extern bool debug_sound_impulse_spam;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct sound_definition;
struct sound_listener;
struct sound_permutation;
struct sound_source;

bool sound_permutation_make_ready(sound_permutation *);
void sound_permutation_add_reference(sound_permutation *chunk);
void sound_permutation_release(sound_permutation *chunk);
long sound_new_impulse(long, unsigned long, sound_source *, long, bool (*)(long, void const *, sound_source *), void (*)(long, void const *, long, long, sound_permutation const *, real), void const *, short);
real sound_scale_random_value(real base_lower_bound, real base_upper_bound, real lower_bound_modifier, real upper_bound_modifier, real scale);
bool sound_try_and_get(long sound_index);
void sound_enable(bool enabled);
real sound_manager_master_gain(short class_index);
sound_listener *listener_get(long index);
bool sound_valid_for_channel(sound_definition const *definition, short channel_type);
real fabs(real);
real sqrt(real);
void channel_properties_initialize_from_sound_definition(short, long, s_sound_channel_properties *);
real pow(real, real);
real limit_pitch(real desired_pitch, real old_pitch, real maximum_bend);

/* ---------- inline code */

inline unsigned short sound_source_quantize_cone_angle(real cone_angle)
{
	return (unsigned short)quantize_real(PIN(cone_angle, 0.0f, _pi), 0.0f, _pi, SHORT_BITS, false);
}

#endif // __SOUND_MANAGER_H__
