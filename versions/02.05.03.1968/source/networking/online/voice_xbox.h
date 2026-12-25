#ifndef __VOICE_XBOX_H__
#define __VOICE_XBOX_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "input/controllers.h"
#include "networking/online/voice.h"
#include "saved_games/player_profile.h"

/* ---------- forward declarations */

enum e_map_memory_configuration;
class c_network_session;
struct _XALLOC_ATTRIBUTES;
struct player_datum;
struct s_network_session_player;

/* ---------- prototypes */

bool voice_device_is_connected(char controller_index);
// does not compile yet: void voice_set_voice_mask(char controller_index, s_voice_mask const *mask);
void voice_initialize(void);
void voice_update(void);
// does not compile yet: void voice_queue_received_packet(s_xuid const *sender_player_index, void *packet, long packet_size);
void voice_dispose(void);
e_voice_processing_mode voice_device_get_processing_mode(char controller_index);
void voice_device_set_processing_mode(char controller_index, e_voice_processing_mode mode);

/* ---------- globals */

extern bool g_network_voice_diagnostics;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct s_voice_mask;
struct s_xuid;

// does not compile yet: bool voice_game_player_is_talking(s_xuid const *);
void voice_get_voice_mask(char, s_voice_mask *);
// does not compile yet: void voice_toggle_chat_to_game_player(char, s_xuid const *, bool);
void voice_register_speech_recognition_bank(void *);

#endif // __VOICE_XBOX_H__
