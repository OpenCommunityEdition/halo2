#ifndef __CAMERA_POINT_GAME_VIEW_MESSAGE_HANDLER_H__
#define __CAMERA_POINT_GAME_VIEW_MESSAGE_HANDLER_H__
#pragma once

/* ---------- headers */

#include "math/integer_math.h"
#include "sapien/game_view_message.h"

/* ---------- constants */

/* global_camera_point_editing_flags_value */
enum
{
	_camera_point_editing_edit_selected_bit = 0,

	NUMBER_OF_CAMERA_POINT_EDITING_FLAGS
};

/* ---------- types */

struct flags_definition;
struct scenario_cutscene_camera_point;
template<typename t_type> class block_interface_wrapper;

class camera_point_game_view_message_handler : public self_registered_game_view_message_handler
{
private:
	virtual bool can_handle_type(game_view_message_descriptor const &descriptor);
	virtual void process_post(game_view_message const &message);
	virtual void cleanup_handler();

	void render(game_view_message const &message, block_interface_wrapper<scenario_cutscene_camera_point> &camera_points);
	bool handle_key_press(game_view_message const &message, block_interface_wrapper<scenario_cutscene_camera_point> &camera_points);
	void adjust_camera_placement(scenario_cutscene_camera_point *camera_point);

	bool unknown_04;
	bool old_use_roll;
	short relative_object_name_index;
	short relative_object_render_ticks;
};

/* ---------- globals */

extern flags_definition camera_point_editing_flags_definition;
extern unsigned long global_camera_point_editing_flags_value;

#endif // __CAMERA_POINT_GAME_VIEW_MESSAGE_HANDLER_H__
