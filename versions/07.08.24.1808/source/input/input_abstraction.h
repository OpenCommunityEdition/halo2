#ifndef __INPUT_ABSTRACTION_H__
#define __INPUT_ABSTRACTION_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

#include <stdio.h>

/* ---------- forward declarations */

enum e_controller_index;
union real_euler_angles2d;
struct s_controller_settings;

/* ---------- constants */

/* 2007: the controls of gamepad, keyboard and mouse. The names are those of the control file (control_names in input_abstraction.cpp);
the assertions have NUMBER_OF_EXTENDED_CONTROL_BUTTONS and the four _extended_button_gamepad_... */
enum
{
	_button_jump = 0,
	_button_trick,
	_button_brake,
	_button_switch_grenade,
	_button_switch_weapon,
	_button_melee_attack,
	_button_flashlight,
	_button_throw_grenade,
	_button_speed_boost,
	_button_e_brake,
	_button_fire,
	_button_start,
	_button_back,
	_button_crouch,
	_button_scope_zoom,
	_button_scope_zoom_in,
	_button_scope_zoom_out,
	_button_lean_left,
	_button_lean_right,
	_button_accept,
	_button_cancel,
	_button_banshee_bomb,
	_button_dual_wield_primary_fire,
	_button_dual_wield_secondary_fire,
	_button_vehicle_primary_fire,
	_button_vehicle_secondary_fire,
	_button_text_chat_toggle,
	_button_text_chat_team,
	_button_ui_scroll_up,
	_button_ui_scroll_down,
	_button_team_voice,
	_button_flip_vehicle,
	_button_touch_device,
	_button_enter_vehicle,
	_button_board_vehicle,
	_button_evict_from_vehicle,
	_button_trade_weapon,
	_button_pick_up_primary_weapon,
	_button_pick_up_primary_multiplayer_weapon,
	_button_pick_up_secondary_weapon,
	_button_pick_up_secondary_multiplayer_weapon,
	_button_put_away_secondary_weapon,
	_button_put_away_or_drop_secondary_weapon,
	_button_reload,
	_button_exit_vehicle,
	NUMBER_OF_CONTROL_BUTTONS,

	_extended_button_move_forward = NUMBER_OF_CONTROL_BUTTONS,
	_extended_button_move_backward,
	_extended_button_strafe_left,
	_extended_button_strafe_right,
	_extended_button_mouse_yaw_left,
	_extended_button_mouse_yaw_right,
	_extended_button_mouse_pitch_forward,
	_extended_button_mouse_pitch_backward,
	_extended_button_gamepad_yaw_left,
	_extended_button_gamepad_yaw_right,
	_extended_button_gamepad_pitch_forward,
	_extended_button_gamepad_pitch_backward,
	NUMBER_OF_EXTENDED_CONTROL_BUTTONS,

	/* names of others for the same: 2004 and player_control.cpp */
	_button_action_reload = _button_reload,
	_extended_button_scoreboard = _button_back
};

/* 2007: the buttons of game_input_state, gamepad and keyboard. Only NUMBER_OF_EXTENDED_CONTROL_BUTTONS is a name of the original. */
enum
{
	_extended_button_scoreboard = 12,
	NUMBER_OF_EXTENDED_CONTROL_BUTTONS = 57
};

enum e_button_preset
{
	_button_preset_standard = 0,
	_button_preset_south_paw,
	_button_preset_boxer,
	_button_preset_green_thumb,
	k_number_of_button_presets
};

enum e_joystick_preset
{
	_joystick_preset_standard = 0,
	_joystick_preset_south_paw,
	_joystick_preset_legacy,
	_joystick_preset_legacy_south_paw,
	k_number_of_joystick_presets
};

/* input_abstraction_update_device_changes flags */
enum
{
	_device_change_controller0_removed_bit = 0,
	_device_change_controller1_removed_bit,
	_device_change_controller2_removed_bit,
	_device_change_controller3_removed_bit,
	_device_change_mutop0_removed_bit,
	_device_change_mubottom0_removed_bit,
	_device_change_mutop1_removed_bit,
	_device_change_mubottom1_removed_bit,
	_device_change_mutop2_removed_bit,
	_device_change_mubottom2_removed_bit,
	_device_change_mutop3_removed_bit,
	_device_change_mubottom3_removed_bit,
	_device_change_controller0_inserted_bit,
	_device_change_controller1_inserted_bit,
	_device_change_controller2_inserted_bit,
	_device_change_controller3_inserted_bit,
	_device_change_mutop0_inserted_bit,
	_device_change_mubottom0_inserted_bit,
	_device_change_mutop1_inserted_bit,
	_device_change_mubottom1_inserted_bit,
	_device_change_mutop2_inserted_bit,
	_device_change_mubottom2_inserted_bit,
	_device_change_mutop3_inserted_bit,
	_device_change_mubottom3_inserted_bit,
	NUMBER_OF_DEVICE_CHANGE_FLAGS,

	DEVICES_REMOVED = FLAG_RANGE(_device_change_controller0_removed_bit, _device_change_mubottom3_removed_bit),
	DEVICES_INSERTED = FLAG_RANGE(_device_change_controller0_inserted_bit, _device_change_mubottom3_inserted_bit)
};

/* ---------- types */

struct s_input_preferences;

struct gamepad_input_preferences
{
	long get_button_for_control(long game_control, long *out_device) const;
	char const *get_button_name_for_control(long game_control) const;

	real mouse_yaw_rate;
	real mouse_pitch_rate;
	real yaw_rate;
	real pitch_rate;
	bool invert_look;
	bool mouse_invert_look;
	bool invert_aircraft_control;
	s_input_control controls[NUMBER_OF_EXTENDED_CONTROL_BUTTONS];
	long active_input;
	real binary_yaw_rate;
	real binary_pitch_rate;
	real stick_threshold;
	real mouse_delta_threshold;
	real mouse_wheel_threshold;
	bool invert_dual_wield;
	real mouse_acceleration;
	word dead_zone_left_x;
	word dead_zone_left_y;
	word dead_zone_right_x;
	word dead_zone_right_y;
};

/* the name that the structure had on the board before input_abstraction.cpp was converted */
#define s_input_preferences gamepad_input_preferences

struct game_input_state
{
	byte button_frames[NUMBER_OF_CONTROL_BUTTONS];
	word button_msec[NUMBER_OF_CONTROL_BUTTONS];
	real primary_trigger;
	real secondary_trigger;
	real forward_movement;
	real strafe;
	real mouse_yaw;
	real mouse_pitch;
	real gamepad_yaw;
	real gamepad_pitch;
	real mouse_lookstick_pitch; /* never inverted */
	real gamepad_lookstick_pitch; /* never inverted */
	unsigned __int64 dual_wield_conflicting_controls; /* the controls that share a button with those for firing two weapons */
};

/* the preferences of 2007 with the keyboard; the names of the members are ours */
enum
{
	MAX_BUTTONS_PER_CONTROL = 8,
	k_input_control_count = 57
};

struct s_input_control
{
	long button_count;
	struct
	{
		long device;
		long button;
		long modifier;
	} buttons[MAX_BUTTONS_PER_CONTROL];
};

struct s_input_preferences
{
	real yaw_rate;
	real pitch_rate;
	real default_yaw_rate;
	real default_pitch_rate;
	bool unknown10;
	bool unknown11;
	bool unknown12;
	s_input_control controls[k_input_control_count];
	long unknown1658;
	real unknown165C;
	real unknown1660;
	real unknown1664;
	real unknown1668;
	real unknown166C;
	bool unknown1670;
	real unknown1674;
	word unknown1678;
	word unknown167A;
	word unknown167C;
	word unknown167E;
};

/* ---------- prototypes */

void input_abstraction_initialize(void);
void input_abstraction_dispose(void);
void input_abstraction_reset_controller_detection_timer(void);
long input_abstraction_get_primary_fire_button(long unit_index);
long input_abstraction_get_secondary_fire_button(long unit_index);
void input_abstraction_set_active_input(e_controller_index controller_index, long active_input);
long input_abstraction_get_active_input(e_controller_index controller_index);
bool input_type_is_mouse_and_keyboard(long input_type);
void input_abstraction_update(void);
s_input_button_mapping input_abstraction_get_button_mapping(long game_control, long button_index, gamepad_input_preferences const *preferences);
bool input_abstraction_control_is_mapped(long game_control);
void input_abstraction_read_control_file(FILE *f, gamepad_input_preferences *preferences);
char const *input_abstraction_get_language_name(void);
long input_abstraction_get_localized_key(long key_code);
bool control_is_text_chat(long game_control);
bool control_is_reserved_for_interface(long game_control);
bool input_abstraction_get_default_preferences(gamepad_input_preferences *preferences, short joystick_preset, byte button_preset, byte keyboard_preset, bool caller_handles_failures);
void input_abstraction_controller_settings_to_preferences(gamepad_input_preferences *preferences, s_controller_settings const *controller_settings);
void input_abstraction_preferences_to_controller_settings(gamepad_input_preferences const *preferences, s_controller_settings *controller_settings);
void input_abstraction_get_controller_preferences(e_controller_index controller_index, gamepad_input_preferences *preferences);
void input_abstraction_get_controller_preferences(e_controller_index controller_index, s_input_preferences *preferences);
void input_abstraction_set_controller_preferences(e_controller_index controller_index, gamepad_input_preferences const *preferences);
void input_abstraction_get_input_state(e_controller_index controller_index, game_input_state *input_state);
byte input_abstraction_get_button_frames(e_controller_index controller_index, long button_index);
void input_abstraction_update_device_changes(unsigned long device_change_flags);
long input_abstraction_get_button_frames(e_controller_index controller_index, long button_index);
void input_abstraction_get_player_look_angular_velocity(e_controller_index controller_index, real_euler_angles2d *angular_velocity);
bool input_abstraction_get_default_preferences(s_input_preferences *preferences, short joystick_preset, byte button_preset, byte keyboard_preset, bool caller_handles_failures);
void input_abstraction_preferences_to_controller_settings(s_input_preferences const *preferences, s_controller_settings *controller_settings);

/* ---------- globals */

static real const k_player_default_look_yaw_rate = 120.0f;
static real const k_player_default_look_pitch_rate = 60.0f;

#endif // __INPUT_ABSTRACTION_H__
