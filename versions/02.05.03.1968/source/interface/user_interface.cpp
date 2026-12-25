/* ---------- headers */

#include "cseries/cseries.h"
#include "bink/bink_playback.h"
#include "cache/cache_files.h"
#include "cseries/cseries_errors.h"
#include "input/controllers.h"
#include "interface/error_dialog_channel.h"
#include "interface/gameshell_background_channel.h"
#include "interface/gameshell_channel.h"
#include "interface/screens/screen_custom_game_map_select.h"
#include "interface/screens/screen_multiplayer_pregame_lobby.h"
#include "interface/screens/screen_pause_game.h"
#include "interface/screens/screen_postgame_statistics.h"
#include "interface/screens/screen_press_start_introduction.h"
#include "interface/screens/screen_single_player_profile_select.h"
#include "interface/signal_slot.h"
#include "interface/user_interface.h"
#include "interface/user_interface_channel.h"
#include "interface/user_interface_controller.h"
#include "interface/user_interface_memory.h"
#include "interface/user_interface_text.h"
#include "interface/user_interface_widget.h"
#include "interface/user_interface_widget_button.h"
#include "interface/user_interface_widget_list.h"
#include "interface/user_interface_widget_list_item.h"
#include "interface/user_interface_widget_tab_view.h"
#include "interface/user_interface_widget_table_view.h"
#include "interface/user_interface_widget_window.h"
#include "main/console.h"
#include "math/integer_math.h"
#include "networking/online/online.h"
#ifdef _XBOX
#include "networking/online/online_account_xbox.h"
#include "networking/online/online_task_xbox.h"
#include "networking/online/online_xbox.h"
#endif
#include "scenario/scenario.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\interface\\user_interface.cpp"

enum
{
	k_user_interface_memory_size = 0x10000,
	k_maximum_screens_to_dispose = 20
};

/* ---------- types */

struct s_user_interface_globals
{
	s_user_interface_tag_globals *tag_globals;
	bool background_rendered;
	bool game_shell_active;
	bool unknown6;
	short loaded_scenario_type;
	real near_clip_plane_distance;
	real projection_plane_distance;
	real far_clip_plane_distance;
	c_gameshell_background_channel gameshell_background_channel;
	c_gameshell_channel gameshell_channels[k_number_of_render_windows];
	c_user_interface_channel gameshell_dialog_channels[k_number_of_render_windows];
	c_error_dialog_channel error_dialog_channels[k_number_of_render_windows];
	c_screen_widget *screens_to_dispose[k_maximum_screens_to_dispose];
	long online_logon_task_index;
};

/* ---------- prototypes */

static void user_interface_process_unhandled_event(s_event_record *event);

/* ---------- globals */

s_user_interface_globals g_user_interface_globals;

c_signal1<short> g_signal_controller_inserted;
c_signal1<short> g_signal_controller_removed;
c_signal1<short> g_signal_memory_unit_inserted;
c_signal1<short> g_signal_memory_unit_removed;
c_signal1<short> g_signal_microphone_inserted;
c_signal1<short> g_signal_microphone_removed;
c_signal1<short> g_signal_headphone_inserted;
c_signal1<short> g_signal_headphone_removed;
c_signal0 g_signal_network_game_data_updated;
c_signal1<short> g_signal_xbox_live_invite;

/* ---------- code */

void user_interface_initialize()
{
	g_user_interface_globals.tag_globals = NULL;
	g_user_interface_globals.background_rendered = false;
	g_user_interface_globals.game_shell_active = false;
	g_user_interface_globals.loaded_scenario_type = NONE;
	g_user_interface_globals.near_clip_plane_distance = 0.0f;
	g_user_interface_globals.projection_plane_distance = 0.0f;
	g_user_interface_globals.far_clip_plane_distance = 0.0f;
	g_user_interface_globals.gameshell_background_channel.initialize();

	for (long i = 0; i < k_number_of_render_windows; i++)
	{
		g_user_interface_globals.gameshell_channels[i].initialize();
		g_user_interface_globals.gameshell_channels[i].set_window_index((e_window_index)i);
		g_user_interface_globals.gameshell_dialog_channels[i].initialize();
		g_user_interface_globals.gameshell_dialog_channels[i].set_window_index((e_window_index)i);
		g_user_interface_globals.error_dialog_channels[i].initialize();
		g_user_interface_globals.error_dialog_channels[i].set_window_index((e_window_index)i);
	}

	csmemset(g_user_interface_globals.screens_to_dispose, 0, sizeof(g_user_interface_globals.screens_to_dispose));
	g_user_interface_globals.online_logon_task_index = NONE;

	g_signal_controller_inserted.initialize();
	g_signal_controller_removed.initialize();
	g_signal_memory_unit_inserted.initialize();
	g_signal_memory_unit_removed.initialize();
	g_signal_microphone_inserted.initialize();
	g_signal_microphone_removed.initialize();
	g_signal_headphone_inserted.initialize();
	g_signal_headphone_removed.initialize();
	g_signal_network_game_data_updated.initialize();
	g_signal_xbox_live_invite.initialize();

	user_interface_memory_initialize(k_user_interface_memory_size);
	user_interface_controller_initialize();
	g_user_interface_globals.online_logon_task_index = NONE;
}

void user_interface_dispose()
{
	g_user_interface_globals.gameshell_background_channel.dispose();

	for (long i = 0; i < k_number_of_render_windows; i++)
	{
		g_user_interface_globals.gameshell_channels[i].dispose();
		g_user_interface_globals.gameshell_dialog_channels[i].dispose();
		g_user_interface_globals.error_dialog_channels[i].dispose();
	}

	user_interface_controller_dispose();
	user_interface_memory_dispose();
}

void user_interface_initialize_for_new_map()
{
	char const *interface_tag_names[] =
	{
		"ui\\single_player",
		"ui\\multiplayer",
		"ui\\main_menu"
	};
	scenario *scenario = global_scenario_try_and_get();
	s_user_interface_tag_globals *tag_globals = NULL;

	if (scenario != NULL)
	{
		long tag_index = tag_loaded(USER_INTERFACE_GLOBALS_DEFINITION_TAG, interface_tag_names[scenario->type]);

		if (tag_index != NONE)
		{
			tag_globals = (s_user_interface_tag_globals *)tag_get(USER_INTERFACE_GLOBALS_DEFINITION_TAG, tag_index);
		}

		g_user_interface_globals.loaded_scenario_type = scenario->type;

		switch (scenario->type)
		{
		}
	}

	g_user_interface_globals.tag_globals = tag_globals;
	g_user_interface_globals.gameshell_background_channel.initialize_for_new_map();

	for (long i = 0; i < k_number_of_render_windows; i++)
	{
		g_user_interface_globals.gameshell_channels[i].initialize_for_new_map();
		g_user_interface_globals.gameshell_dialog_channels[i].initialize_for_new_map();
		g_user_interface_globals.error_dialog_channels[i].initialize_for_new_map();
	}
}

void user_interface_dispose_from_old_map()
{
	g_user_interface_globals.gameshell_background_channel.dispose_from_old_map();

	for (long i = 0; i < k_number_of_render_windows; i++)
	{
		g_user_interface_globals.gameshell_channels[i].dispose_from_old_map();
		g_user_interface_globals.gameshell_dialog_channels[i].dispose_from_old_map();
		g_user_interface_globals.error_dialog_channels[i].dispose_from_old_map();
	}

	g_user_interface_globals.game_shell_active = false;
}

void user_interface_load_tags_for_scenario(long scenario_tag_index)
{
}

void user_interface_unload_tags(void)
{
	g_user_interface_globals.tag_globals = NULL;
}

void user_interface_update(void)
{
	user_interface_update_tag_globals();
	user_interface_controller_update();

	for (long screen_index = 0; screen_index < k_maximum_screens_to_dispose; screen_index++)
	{
		if (g_user_interface_globals.screens_to_dispose[screen_index] != NULL)
		{
			user_interface_dispose_screen_internal(g_user_interface_globals.screens_to_dispose[screen_index]);
			g_user_interface_globals.screens_to_dispose[screen_index] = NULL;
		}
		else
		{
			break;
		}
	}

	g_user_interface_globals.gameshell_background_channel.update();

	for (long i = 0; i < k_number_of_render_windows; i++)
	{
		g_user_interface_globals.gameshell_channels[i].update();
		g_user_interface_globals.gameshell_dialog_channels[i].update();
		g_user_interface_globals.error_dialog_channels[i].update();
	}

	if (user_interface_online_connection_active())
	{
		e_online_logon_result progress = user_interface_get_online_logon_progress();

		switch (progress)
		{
		case _online_logon_none:
			break;
		case _online_logon_pending:
			break;
		case _online_logon_connection_established:
			break;
		case _online_logon_update_required:
			error(_error_silent, "buckle-up, we are auto-updating...");
			online_begin_title_update();
			break;
		default:
			user_interface_online_logout_everyone();
			break;
		}
	}
}

void user_interface_render_begin()
{
	g_user_interface_globals.background_rendered = false;
}

void user_interface_render_end()
{
}

void user_interface_render(e_window_index window, rectangle2d const *bounds)
{
	match_assert(THIS_FILE, 340, window<k_number_of_render_windows);

	if (!bink_playback_active())
	{
		if (!g_user_interface_globals.background_rendered)
		{
			g_user_interface_globals.gameshell_background_channel.render(bounds);
		}

		g_user_interface_globals.gameshell_channels[window].render(bounds);
		g_user_interface_globals.gameshell_dialog_channels[window].render(bounds);
		g_user_interface_globals.error_dialog_channels[window].render(bounds);
	}

	g_user_interface_globals.background_rendered = true;
}

bool user_interface_is_active()
{
	bool active = false;

	if (g_user_interface_globals.gameshell_background_channel.active())
	{
		active = true;
	}
	else
	{
		for (long i = 0; !active && i < k_number_of_render_windows; i++)
		{
			active = g_user_interface_globals.gameshell_channels[i].active();
			if (!active)
			{
				active = g_user_interface_globals.gameshell_dialog_channels[i].active();
				if (!active)
				{
					active = g_user_interface_globals.error_dialog_channels[i].active();
				}
			}
		}
	}

	return active;
}

void user_interface_process_one_event(s_event_record *event)
{
	e_window_index window_index;
	bool handled = false;

	match_assert(THIS_FILE, 392, event != NULL);

	if (!bink_playback_active())
	{
		switch (event->controller)
		{
		case _controller0:
			window_index = _window0;
			break;
		case _controller1:
			window_index = _window1;
			break;
		case _controller2:
			window_index = _window2;
			break;
		case _controller3:
			window_index = _window3;
			break;
		default:
			match_unreachable(THIS_FILE, 404);
			break;
		}

		do
		{
			if (g_user_interface_globals.error_dialog_channels[window_index].can_handle_events())
			{
				handled = g_user_interface_globals.error_dialog_channels[window_index].process_one_event(event);
			}
			else if (g_user_interface_globals.gameshell_dialog_channels[window_index].can_handle_events())
			{
				handled = g_user_interface_globals.gameshell_dialog_channels[window_index].process_one_event(event);
			}
			else if (g_user_interface_globals.gameshell_channels[window_index].can_handle_events())
			{
				handled = g_user_interface_globals.gameshell_channels[window_index].process_one_event(event);
			}

			if (!handled && window_index == _console_window)
			{
				user_interface_process_unhandled_event(event);
				break;
			}

			window_index = _console_window;
		}
		while (!handled);
	}
}

real user_interface_get_near_clip_plane_distance()
{
	return g_user_interface_globals.near_clip_plane_distance;
}

real user_interface_get_projection_plane_distance()
{
	return g_user_interface_globals.projection_plane_distance;
}

real user_interface_get_far_clip_plane_distance()
{
	return g_user_interface_globals.far_clip_plane_distance;
}

void user_interface_update_tag_globals(void)
{
	s_user_interface_tag_globals *tag_globals = user_interface_tag_globals_try_and_get();

	if (tag_globals != NULL)
	{
		g_user_interface_globals.near_clip_plane_distance = tag_globals->near_clip_plane_distance;
		g_user_interface_globals.projection_plane_distance = tag_globals->projection_plane_distance;
		g_user_interface_globals.far_clip_plane_distance = tag_globals->far_clip_plane_distance;
	}
}

short user_interface_get_loaded_scenario_type()
{
	return g_user_interface_globals.loaded_scenario_type;
}

void user_interface_advance_to_screen(c_screen_widget *new_screen, s_screen_widget_setup_parameters *parameters)
{
	e_window_index window_index;
	e_user_interface_channel channel_type;
	c_user_interface_channel *channel;

	match_assert(THIS_FILE, 486, new_screen!=NULL);
	match_assert(THIS_FILE, 487, parameters!=NULL);

	window_index = new_screen->get_render_window();
	channel_type = parameters->channel;

	match_assert(THIS_FILE, 493, 0<=window_index && window_index<k_number_of_render_windows);
	match_assert(THIS_FILE, 494, 0<=channel_type && channel_type<k_number_of_user_interface_channels);

	switch (channel_type)
	{
	case _error_dialog_channel:
		channel = &g_user_interface_globals.error_dialog_channels[window_index];
		break;
	case _gameshell_dialog_channel:
		channel = &g_user_interface_globals.gameshell_dialog_channels[window_index];
		break;
	case _gameshell_screen_channel:
		channel = &g_user_interface_globals.gameshell_channels[window_index];
		if (new_screen->get_id() != _screen_press_start_introduction && new_screen->get_id() != _screen_main_menu)
		{
			g_user_interface_globals.gameshell_background_channel.go_forward(NULL, NULL);
		}
		break;
	default:
		match_unreachable(THIS_FILE, 514);
		break;
	}

	channel->go_forward(new_screen, parameters);
}

void user_interface_go_back(e_user_interface_channel channel_type, e_window_index window_index)
{
	match_assert(THIS_FILE, 526, 0<=window_index && window_index<k_number_of_render_windows);

	switch (channel_type)
	{
	case _error_dialog_channel:
		console_printf("cannot back out of error dialogs");
		break;
	case _gameshell_dialog_channel:
		g_user_interface_globals.gameshell_dialog_channels[window_index].go_backward();
		break;
	case _gameshell_screen_channel:
		g_user_interface_globals.gameshell_channels[window_index].go_backward();
		g_user_interface_globals.gameshell_background_channel.go_backward();
		break;
	default:
		match_unreachable(THIS_FILE, 543);
		break;
	}
}

c_user_interface_process *user_interface_get_active_process(e_window_index window_index)
{
	c_user_interface_process *process = g_user_interface_globals.gameshell_channels[window_index].get_active_process();

	return process;
}

long user_interface_locate_tag(e_screen_id screen_id)
{
	s_user_interface_tag_globals *tag_globals = user_interface_tag_globals_get();
	long result = NONE;

	for (long i = 0; i < tag_globals->screen_widgets.count; i++)
	{
		tag_reference *reference = &((tag_reference *)tag_globals->screen_widgets.address)[i];

		if (reference->index != NONE)
		{
			s_user_interface_screen_widget_definition *definition = (s_user_interface_screen_widget_definition *)tag_get(USER_INTERFACE_SCREEN_WIDGET_DEFINITION_TAG, reference->index);

			if (definition->screen_id == screen_id)
			{
				result = reference->index;
				break;
			}
		}
	}

	return result;
}

void user_interface_dispose_screen(c_screen_widget *screen)
{
	bool already_queued = false;
	long i;

	for (i = 0; i < k_maximum_screens_to_dispose; i++)
	{
		if (g_user_interface_globals.screens_to_dispose[i] == screen)
		{
			already_queued = true;
			break;
		}
		if (g_user_interface_globals.screens_to_dispose[i] == NULL)
		{
			break;
		}
	}

	if (!already_queued)
	{
		for (i = 0; i < k_maximum_screens_to_dispose; i++)
		{
			if (g_user_interface_globals.screens_to_dispose[i] == NULL)
			{
				g_user_interface_globals.screens_to_dispose[i] = screen;
				break;
			}
		}

		match_vassert(THIS_FILE, 614, i<k_maximum_screens_to_dispose, "trying to delete too many screens, what is up?");
	}
}

void user_interface_sign_in_controller(char controller_index)
{
	s_screen_widget_setup_parameters parameters;
	c_screen_widget *screen;

	match_assert(THIS_FILE, 627, !user_interface_controller_is_player_profile_valid(controller_index));

	parameters.flags = 0;
	parameters.controller_mask = FLAG(controller_index);
	parameters.channel = _gameshell_dialog_channel;
	parameters.window_index = _console_window;
	csmemset(&parameters.state, NONE, sizeof(parameters.state));
	parameters.load_function = c_screen_single_player_profile_select::load;
	screen = parameters.load_function(&parameters);

	match_assert(THIS_FILE, 639, screen!=NULL);
}

void user_interface_dispose_screen_internal(c_screen_widget *screen)
{
	e_window_index window_index;
	e_user_interface_channel channel_type;
	c_user_interface_channel *channel;
	bool still_active;

	match_assert(THIS_FILE, 649, screen!=NULL);
	match_assert(THIS_FILE, 650, screen->get_parent()==NULL);

	window_index = screen->get_render_window();
	channel_type = screen->get_channel();

	switch (channel_type)
	{
	case _error_dialog_channel:
		channel = &g_user_interface_globals.error_dialog_channels[window_index];
		break;
	case _gameshell_dialog_channel:
		channel = &g_user_interface_globals.gameshell_dialog_channels[window_index];
		break;
	case _gameshell_screen_channel:
		channel = &g_user_interface_globals.gameshell_channels[window_index];
		break;
	case _gameshell_background_channel:
		channel = &g_user_interface_globals.gameshell_background_channel;
		break;
	default:
		match_unreachable(THIS_FILE, 662);
		break;
	}

	channel->dispose_screen(screen);

	still_active = g_user_interface_globals.gameshell_background_channel.active();
	for (long i = 0; !still_active && i < k_number_of_render_windows; i++)
	{
		still_active = g_user_interface_globals.gameshell_channels[i].active() || g_user_interface_globals.gameshell_dialog_channels[i].active() || g_user_interface_globals.error_dialog_channels[i].active();
	}

	if (!still_active)
	{
		g_user_interface_globals.game_shell_active = false;
	}
}

s_user_interface_tag_globals *user_interface_tag_globals_get()
{
	match_vassert(THIS_FILE, 687, g_user_interface_globals.tag_globals!=NULL, "the ui globals tag failed to load");

	return g_user_interface_globals.tag_globals;
}

s_user_interface_tag_globals *user_interface_tag_globals_try_and_get()
{
	return g_user_interface_globals.tag_globals;
}

s_list_item_skin_definition *user_interface_get_list_item_skin(short skin_index)
{
	s_list_item_skin_definition *result = NULL;
	s_user_interface_tag_globals *tag_globals = user_interface_tag_globals_try_and_get();

	if (tag_globals != NULL && skin_index >= 0 && skin_index < tag_globals->list_item_skins.count)
	{
		tag_reference *reference = &((tag_reference *)tag_globals->list_item_skins.address)[skin_index];

		if (reference->index != NONE)
		{
			result = (s_list_item_skin_definition *)tag_get(USER_INTERFACE_LIST_SKIN_DEFINITION_TAG, reference->index);
		}
	}

	return result;
}

void user_interface_enter_game_shell(long entry_point)
{
	if (!g_user_interface_globals.game_shell_active)
	{
		s_screen_widget_setup_parameters parameters;

		g_user_interface_globals.game_shell_active = true;

		switch (entry_point)
		{
		case _main_menu_entry_point_default:
			parameters.flags = FLAG(_screen_widget_setup_clear_history_bit);
			parameters.controller_mask = NONE;
			parameters.channel = _gameshell_screen_channel;
			parameters.window_index = _console_window;
			csmemset(&parameters.state, NONE, sizeof(parameters.state));
			parameters.load_function = c_screen_press_start_introduction::load;
			parameters.load_function(&parameters);
			break;
		case _main_menu_entry_point_splitscreen_pregame:
		case _main_menu_entry_point_server_pregame:
			parameters.flags = FLAG(_screen_widget_setup_clear_history_bit);
			parameters.controller_mask = NONE;
			parameters.channel = _gameshell_screen_channel;
			parameters.window_index = _console_window;
			csmemset(&parameters.state, NONE, sizeof(parameters.state));
			parameters.load_function = c_screen_custom_game_map_select::load;
			parameters.load_function(&parameters);
			break;
		case _main_menu_entry_point_client_pregame:
			parameters.flags = FLAG(_screen_widget_setup_clear_history_bit);
			parameters.controller_mask = NONE;
			parameters.channel = _gameshell_screen_channel;
			parameters.window_index = _console_window;
			csmemset(&parameters.state, NONE, sizeof(parameters.state));
			parameters.load_function = c_screen_multiplayer_pregame_lobby::load;
			parameters.load_function(&parameters);
			break;
		}
	}
	else
	{
		error(_error_silent, "some evil code is trying to load the gameshell ui over itself!");
	}
}

void user_interface_load_postgame_stats()
{
	s_screen_widget_setup_parameters parameters;

	parameters.flags = FLAG(_screen_widget_setup_clear_history_bit);
	parameters.controller_mask = NONE;
	parameters.channel = _gameshell_screen_channel;
	parameters.window_index = _console_window;
	csmemset(&parameters.state, NONE, sizeof(parameters.state));
	parameters.load_function = c_screen_postgame_statistics::load;
	parameters.load_function(&parameters);
}

void user_interface_online_logon(void)
{
	bool need_to_logon = false;
	s_online_user online_users[k_number_of_controllers];
	char controller_index;

	match_assert(THIS_FILE, 817, g_user_interface_globals.online_logon_task_index==NONE);

	csmemset(online_users, 0, sizeof(online_users));

	for (controller_index = user_interface_controller_get_next_controller(k_no_controller);
		controller_index != k_no_controller;
		controller_index = user_interface_controller_get_next_controller(controller_index))
	{
		if (user_interface_controller_xbox_live_account_selected(controller_index) && user_interface_controller_xbox_live_account_passcode_verified(controller_index))
		{
			user_interface_controller_get_xbox_live_account(controller_index, &online_users[controller_index]);
			need_to_logon = true;
		}
	}

	if (need_to_logon)
	{
		g_user_interface_globals.online_logon_task_index = online_logon_players(online_users);
	}
}

void user_interface_online_logout_one_controller(char controller_index)
{
	match_assert(THIS_FILE, 844, user_interface_controller_xbox_live_account_signed_in(controller_index));

	console_printf("XBox Live signout of a single controller not supported currently");
}

void user_interface_online_logout_everyone(void)
{
	for (char controller_index = user_interface_controller_get_next_controller(k_no_controller);
		controller_index != k_no_controller;
		controller_index = user_interface_controller_get_next_controller(controller_index))
	{
		if (user_interface_controller_xbox_live_account_signed_in(controller_index))
		{
			user_interface_online_logout_one_controller(controller_index);
		}
	}

	if (g_user_interface_globals.online_logon_task_index != NONE)
	{
		console_printf("logging out of xbox live...");
		online_logout_players(g_user_interface_globals.online_logon_task_index);
		g_user_interface_globals.online_logon_task_index = NONE;
	}
}

bool user_interface_online_connection_active(void)
{
	return g_user_interface_globals.online_logon_task_index != NONE;
}

e_online_logon_result user_interface_get_online_logon_progress(void)
{
	return g_user_interface_globals.online_logon_task_index != NONE ? online_get_player_logon_results(g_user_interface_globals.online_logon_task_index) : _online_logon_none;
}

void debug_user_interface_load_main_menu()
{
	user_interface_enter_game_shell(_main_menu_entry_point_default);
}

void debug_enable_text_bounds(bool enable)
{
	debug_frame_text_bounds(enable);
}

void user_interface_test_screen(char const *screen_name)
{
}

void user_interface_test_transition_out_console_screen()
{
	if (g_user_interface_globals.gameshell_channels[_console_window].active())
	{
		g_user_interface_globals.gameshell_channels[_console_window].force_transition_out();
	}

	if (g_user_interface_globals.gameshell_background_channel.active())
	{
		g_user_interface_globals.gameshell_background_channel.force_transition_out();
	}
}

s_animation_keyframe_reference *user_interface_globals_get_gameshell_background_animation(short animation_index, long *period_milliseconds, short *direction, short *number_of_keyframes)
{
	return g_user_interface_globals.gameshell_background_channel.get_gameshell_background_animation_keyframes(animation_index, period_milliseconds, direction, number_of_keyframes);
}

c_user_interface_widget *user_interface_globals_get_focused_widget(e_user_interface_channel channel_index, e_window_index window_index)
{
	c_user_interface_channel *channel;

	match_assert(THIS_FILE, 1176, 0<=channel_index && channel_index<k_number_of_user_interface_channels);
	match_assert(THIS_FILE, 1177, 0<=window_index && window_index<k_number_of_render_windows);

	switch (channel_index)
	{
	case _error_dialog_channel:
		channel = &g_user_interface_globals.error_dialog_channels[window_index];
		break;
	case _gameshell_dialog_channel:
		channel = &g_user_interface_globals.gameshell_dialog_channels[window_index];
		break;
	case _gameshell_screen_channel:
		channel = &g_user_interface_globals.gameshell_channels[window_index];
		break;
	case _gameshell_background_channel:
		channel = &g_user_interface_globals.gameshell_background_channel;
		break;
	default:
		match_unreachable(THIS_FILE, 1185);
		break;
	}

	return channel->get_focused_widget();
}

void user_interface_globals_set_focused_widget(e_user_interface_channel channel_index, e_window_index window_index, c_user_interface_widget *widget)
{
	c_user_interface_channel *channel;

	match_assert(THIS_FILE, 1197, 0<=channel_index && channel_index<k_number_of_user_interface_channels);
	match_assert(THIS_FILE, 1198, 0<=window_index && window_index<k_number_of_render_windows);

	switch (channel_index)
	{
	case _error_dialog_channel:
		channel = &g_user_interface_globals.error_dialog_channels[window_index];
		break;
	case _gameshell_dialog_channel:
		channel = &g_user_interface_globals.gameshell_dialog_channels[window_index];
		break;
	case _gameshell_screen_channel:
		channel = &g_user_interface_globals.gameshell_channels[window_index];
		break;
	case _gameshell_background_channel:
		channel = &g_user_interface_globals.gameshell_background_channel;
		break;
	default:
		match_unreachable(THIS_FILE, 1206);
		break;
	}

	channel->set_focused_widget(widget);
}

bool user_interface_overlayed_elements_present(e_window_index window_index)
{
	match_assert(THIS_FILE, 1217, 0<=window_index && window_index<k_number_of_render_windows);

	return g_user_interface_globals.error_dialog_channels[window_index].active() || g_user_interface_globals.gameshell_dialog_channels[window_index].active();
}

/* ---------- private code */

static void user_interface_process_unhandled_event(s_event_record *event)
{
	switch (g_user_interface_globals.loaded_scenario_type)
	{
	case _scenario_type_solo:
		switch (event->type)
		{
		case _event_type_button_press:
			switch (event->component)
			{
			case _controller_component_button_start:
				if (false)
				{
					s_screen_widget_setup_parameters parameters;

					parameters.flags = 0;
					parameters.controller_mask = FLAG(event->controller);
					parameters.channel = _gameshell_screen_channel;
					parameters.window_index = _console_window;
					csmemset(&parameters.state, NONE, sizeof(parameters.state));
					parameters.load_function = c_screen_pause_game::load;
					parameters.load_function(&parameters);
				}
				break;
			}
			break;
		}
		break;
	}
}

/* ---------- public code */

void user_interface_dispose_all_active_ui()
{
	g_user_interface_globals.gameshell_background_channel.dispose();

	for (long i = 0; i < k_number_of_render_windows; i++)
	{
		g_user_interface_globals.gameshell_channels[i].dispose();
		g_user_interface_globals.gameshell_dialog_channels[i].dispose();
	}
}
