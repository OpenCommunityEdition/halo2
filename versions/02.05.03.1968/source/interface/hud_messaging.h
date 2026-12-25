#ifndef __HUD_MESSAGING_H__
#define __HUD_MESSAGING_H__
#pragma once

/* ---------- headers */

#include "text/font_group.h"

/* ---------- forward declarations */

enum string_id;

/* ---------- prototypes */

void scripted_hud_messages_clear(void);
void hud_print_message(long local_player_index, unsigned short const *text);
void scripted_hud_set_flashing_state(bool flash);
void scripted_hud_restart_flashing(void);
void scripted_hud_set_state_message(short message_index);
void scripted_hud_set_objective(short message_index);
void scripted_hud_set_timer_time(short minutes, short seconds);
void scripted_hud_set_timer_warning_cutoff(short minutes, short seconds);
void scripted_hud_set_timer_position(short x, short y, short corner);
void scripted_hud_show_timer(bool enabled);
void scripted_hud_pause_timer(bool paused);
void hud_messaging_initialize(void);
void hud_messaging_dispose(void);
void hud_messaging_initialize_for_new_map(void);
void hud_messaging_dispose_from_old_map(void);
void hud_messaging_globals_update(void);
void hud_messaging_update(long user_index);
void hud_enable_custom_state_message(long user_index, bool enabled);
void hud_set_state_text(long local_player_index, unsigned short const *message);
font_id hud_get_font_index(bool split_screen);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct hud_messaging_datum;
struct icon_hud_element_definition;
union real_argb_color;

hud_messaging_datum *hud_messages_get(long user_index);
short scripted_hud_get_timer_ticks(void);
void scripted_hud_time_code_show(bool show);
void scripted_hud_time_code_start(bool start);
void scripted_hud_time_code_reset(void);
void hud_render_timer(long);
void hud_set_state_message(long local_player_index, short message_index);
void hud_set_state_message_icon(long local_player_index, short custom_icon_index, icon_hud_element_definition const *icon);
void hud_set_state_message_text(long local_player_index, short custom_icon_index, short icon_string_index, bool uses_scenario_names);
unsigned short *hud_messaging_get_objective(void);
void hud_add_item_message(long local_player_index, long item_definition_index, short quantity, char message_offset);
void hud_broadcast_team_message(long victim_player_index, unsigned short const *message);
real_argb_color hud_get_text_color(void);
long hud_remap_icon_for_user_preferences(long icon_index, long user_index);

#endif // __HUD_MESSAGING_H__
