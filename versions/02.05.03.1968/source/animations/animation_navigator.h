#ifndef __ANIMATION_NAVIGATOR_H__
#define __ANIMATION_NAVIGATOR_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/string_ids.h"

/* ---------- classes */

class c_animation2_impulse_navigator
{
public:
	long unknown_00;
	long unknown_04;
	long unknown_08;
	long unknown_0c;
	long unknown_10;
	long unknown_14;
};

class c_animation2_graph_navigator
{
public:
	unsigned long m_flags;
	c_animation2_impulse_navigator m_impulse;
	string_id m_goal_mode;
	string_id m_goal_state;
	long unknown_24;
	long m_graph_index;
	long m_mode_index;
	long m_weapon_class_index;
	long m_weapon_type_index;
};

#endif // __ANIMATION_NAVIGATOR_H__
