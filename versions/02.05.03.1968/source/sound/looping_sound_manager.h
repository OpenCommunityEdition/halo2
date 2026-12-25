#ifndef __LOOPING_SOUND_MANAGER_H__
#define __LOOPING_SOUND_MANAGER_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

enum e_looping_sound_refresh_state;
struct real_decibel;
struct s_sound_output_parameters;
struct sound_source;
struct s_data_array;

/* ---------- prototypes */

bool looping_sound_initialize(void);
void looping_sound_dispose_from_old_map(void);
void looping_sound_dispose(void);
bool sound_refresh_looping(long definition_index, unsigned long playback_flags, long identifier, long controller_identifier, sound_source *in_source, short refresh_state, bool loop_flags, real force_stop_time);
void process_looping_sounds(void);
void update_channel_for_looping_sound(short channel_index, real fade);

/* ---------- globals */

extern s_data_array *g_looping_sound_data;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

class c_looping_sound_controller;
struct loop_impulse_sound_tracking_data;
struct looping_sound_datum;
struct sound_source;

c_looping_sound_controller *get_looping_controller(looping_sound_datum *, long);
c_looping_sound_controller *looping_sound_controller_get(long);
void sound_refresh_looping_controller(long, sound_source const *);
void looping_sound_stop(long looping_sound_identifier, long sound_datum_index, long unused_stop_reason);
bool track_loop_impulse_sound(long looping_sound_index, loop_impulse_sound_tracking_data const *track_data, sound_source *source);

#endif // __LOOPING_SOUND_MANAGER_H__
