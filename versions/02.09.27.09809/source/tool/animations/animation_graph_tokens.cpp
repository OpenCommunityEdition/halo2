/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/animations/animation_graph_tokens.h"

#include "animations/animation_constants.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"

#include <string.h>

/* ---------- constants */

#define THIS_FILE ".\\animations\\animation_graph_tokens.cpp"

enum e_token_match
{
	_token_match_prefix = 0,
	_token_match_suffix,
	_token_match_substring,
	_token_match_exact
};

/* ---------- prototypes */

static bool parse_transition_token(char const *token, long *variant);
bool animation_token_matches(char const *token, char const *match, long match_type);
long animation_token_list_find(char const *token, s_animation_token_list const *list, long match_type);
long animation_damage_region_from_string_id(string_id region);

/* ---------- globals */

static char const *overlay_token_strings[] =
{
	"aim_",
	"weapon_up",
	"weapon_down",
	"look",
	"steering"
};

static s_animation_token_list overlay_tokens = { NUMBEROF(overlay_token_strings), overlay_token_strings };

static char const *replacement_token_strings[] =
{
	"lift_",
	"vault_",
	"throw_",
	"push_"
};

static s_animation_token_list replacement_tokens = { NUMBEROF(replacement_token_strings), replacement_token_strings };

static char const *action_token_strings[] =
{
	"move_",
	"jump_",
	"dive_",
	"evade_"
};

static s_animation_token_list action_tokens = { NUMBEROF(action_token_strings), action_token_strings };

static char const *speed_token_strings[] =
{
	"walk",
	"run",
	"sprint"
};

static s_animation_token_list speed_tokens = { NUMBEROF(speed_token_strings), speed_token_strings };

static char const *size_token_strings[] =
{
	"small",
	"medium",
	"large"
};

static s_animation_token_list size_tokens = { NUMBEROF(size_token_strings), size_token_strings };

/* ---------- code */

static bool parse_transition_token(char const *token, long *variant)
{
	bool result;

	if ((strlen(token) != 1 && strlen(token) != 2) || token[0] != '2')
	{
		result = false;
	}
	else
	{
		result = true;
		*variant = 0;
		if (strlen(token) == 2)
		{
			switch (token[1])
			{
				case 'a':
					*variant = 1;
					break;
				case 'b':
					*variant = 2;
					break;
				case 'c':
					*variant = 3;
					break;
				case 'd':
					*variant = 4;
					break;
				default:
					*variant = 0;
					break;
			}
		}
	}

	return result;
}

void c_animation_graph_tokens::set_name(char const *name)
{
	char buffer[128];
	char *start;
	char *end;
	char *character;

	m_transition_variant = NONE;
	strncpy(buffer, name, sizeof(buffer));

	start = buffer;
	while (*start == ' ')
	{
		start++;
	}

	end = &buffer[strlen(buffer) - 1];
	while (end >= buffer && *end == ' ')
	{
		end--;
	}
	end[1] = '\0';

	for (character = start; *character; character++)
	{
		if (*character == ' ')
		{
			*character = ':';
		}
	}

	character = strstr(buffer, "device_");
	if (character == buffer)
	{
		character[6] = ':';
	}

	m_name = string_id_new(start);
}

void c_animation_graph_tokens::build_tokens()
{
	m_token_count = 0;
	m_transition_variant = NONE;

	if (m_name != _string_id_invalid)
	{
		char buffer[128];
		char *string;
		bool done;

		string_id_get_string(m_name, buffer);
		string = buffer;
		done = false;

		for (long i = 0; i < k_maximum_animation_graph_tokens && !done; i++)
		{
			char *token = strtok_debug(string, ":");

			string = NULL;
			if (token && strncmp(token, "var", strlen("var")))
			{
				if (m_token_count < k_maximum_animation_graph_tokens)
				{
					m_token_count++;
					m_tokens[i] = string_id_new(token);
					parse_transition_token(token, &m_transition_variant);
				}
			}
			else
			{
				done = true;
			}
		}
	}
}

bool animation_token_matches(char const *token, char const *match, long match_type)
{
	switch (match_type)
	{
		case _token_match_prefix:
			if (strncmp(token, match, strlen(match)) == 0)
			{
				return true;
			}
			break;

		case _token_match_suffix:
		{
			char reversed_token[128];
			char reversed_match[128];

			csstrnzcpy(reversed_token, token, sizeof(reversed_token));
			_strrev(reversed_token);
			csstrnzcpy(reversed_match, match, sizeof(reversed_match));
			_strrev(reversed_match);
			if (strncmp(reversed_token, reversed_match, strlen(reversed_match)) == 0)
			{
				return true;
			}
			break;
		}

		case _token_match_substring:
			if (strstr(token, match))
			{
				return true;
			}
			break;

		case _token_match_exact:
			if (strcmp(token, match) == 0)
			{
				return true;
			}
			break;
	}

	return false;
}

long animation_token_list_find(char const *token, s_animation_token_list const *list, long match_type)
{
	for (long i = 0; i < list->count; i++)
	{
		if (animation_token_matches(token, list->tokens[i], match_type))
		{
			return i;
		}
	}

	return NONE;
}

long c_animation_graph_tokens::get_token_type(unsigned long index) const
{
	string_id token = get_token(index);
	char const *token_string = get_token_string(index);
	long variant;

	if (parse_transition_token(token_string, &variant))
	{
		return _animation_token_transition;
	}
	if (token == _string_id_any)
	{
		return _animation_token_any;
	}
	if (token == _string_id_first_person)
	{
		return _animation_token_first_person;
	}
	if (token == _string_id_weapon)
	{
		return _animation_token_weapon;
	}
	if (token == _string_id_vehicle)
	{
		return _animation_token_vehicle;
	}
	if (token == _string_id_suspension || token == _string_id_tread)
	{
		return _animation_token_vehicle_part;
	}
	if (token == _string_id_device)
	{
		return _animation_token_device;
	}
	if (token == _string_id_object)
	{
		return _animation_token_object;
	}
	if (animation_token_list_find(token_string, &action_tokens, _token_match_prefix) != NONE)
	{
		return _animation_token_action;
	}
	if (animation_token_list_find(token_string, &animation_damage_type_tokens, _token_match_exact) != NONE)
	{
		return _animation_token_damage;
	}
	if (animation_token_list_find(token_string, &replacement_tokens, _token_match_prefix) != NONE && token != _string_id_throw_grenade && token != _string_id_throw_overheated)
	{
		return _animation_token_replacement;
	}
	if (animation_token_list_find(token_string, &overlay_tokens, _token_match_prefix) != NONE)
	{
		return _animation_token_overlay;
	}
	if (animation_token_list_find(token_string, &size_tokens, _token_match_exact) != NONE)
	{
		return _animation_token_size;
	}
	if (animation_token_list_find(token_string, &speed_tokens, _token_match_exact) != NONE)
	{
		return _animation_token_speed;
	}

	return _animation_token_none;
}

long c_animation_graph_tokens::find_token_type(long type) const
{
	long result = NONE;

	for (unsigned long i = 0; i < m_token_count; i++)
	{
		if (get_token_type(i) == type)
		{
			result = i;
		}
	}

	return result;
}

void c_animation_graph_tokens::insert_token(unsigned long insert_at, string_id token)
{
	match_assert(THIS_FILE, 385, insert_at<m_token_count);

	if (m_token_count < k_maximum_animation_graph_tokens)
	{
		for (long i = k_maximum_animation_graph_tokens - 2; i >= (long)insert_at; i--)
		{
			m_tokens[i + 1] = m_tokens[i];
		}

		m_tokens[insert_at] = token;
		m_token_count++;
	}
}

long animation_damage_region_from_string_id(string_id region)
{
	if (region == _string_id_gut)
	{
		return 0;
	}
	if (region == _string_id_chest)
	{
		return 1;
	}
	if (region == _string_id_head)
	{
		return 2;
	}
	if (region == _string_id_l_arm)
	{
		return 3;
	}
	if (region == _string_id_l_hand)
	{
		return 4;
	}
	if (region == _string_id_l_leg)
	{
		return 5;
	}
	if (region == _string_id_l_foot)
	{
		return 6;
	}
	if (region == _string_id_r_arm)
	{
		return 7;
	}
	if (region == _string_id_r_hand)
	{
		return 8;
	}
	if (region == _string_id_r_leg)
	{
		return 9;
	}

	return region == _string_id_r_foot ? 10 : NONE;
}

string_id c_animation_graph_tokens::combine_tokens(long start_index, long index_count) const
{
	char buffer[128];

	match_assert(THIS_FILE, 564, start_index+index_count <= m_token_count);

	csmemset(buffer, 0, sizeof(buffer));

	for (long i = 0; i < index_count; i++)
	{
		char const *token;

		if (i > 0)
		{
			strncat_debug(buffer, ":", sizeof(buffer) - strlen(buffer));
		}
		token = get_token_string(start_index + i);
		strncat_debug(buffer, token, sizeof(buffer) - strlen(buffer));
	}

	return string_id_new(buffer);
}

void c_animation_graph_tokens::convert_old_names()
{
	static string_id stand = string_id_new("stand");
	static string_id alert = string_id_new("alert");
	static string_id aim_still = string_id_new("aim_still");
	static string_id aim_moving = string_id_new("aim_moving");

	for (unsigned long token_index = 0; token_index < m_token_count; token_index++)
	{
		if (m_tokens[token_index] == stand)
		{
			m_tokens[token_index] = _string_id_combat;
		}
		else if (m_tokens[token_index] == alert)
		{
			m_tokens[token_index] = _string_id_patrol;
		}
		else if (m_tokens[token_index] == aim_still)
		{
			m_tokens[token_index] = _string_id_aim_still_up;
		}
		else if (m_tokens[token_index] == aim_moving)
		{
			m_tokens[token_index] = _string_id_aim_move_up;
		}
	}

	{
		char name[128];
		char new_name[128];
		char token[128];

		string_id_get_string(m_name, name);
		csmemset(new_name, 0, sizeof(new_name));
		csmemset(token, 0, sizeof(token));

		char *string = name;
		bool done = false;
		bool first = true;
		char underscore[] = "_";
		char const *separators = underscore;

		if (strstr(name, ":"))
		{
			separators = ":";
		}

		for (long i = 0; i < k_maximum_animation_graph_tokens && !done; i++)
		{
			char *next_token = strtok_debug(string, separators);

			string = NULL;
			if (next_token == NULL)
			{
				done = true;
			}
			else
			{
				csnzprintf(token, sizeof(token), "%s", next_token);

				if (strncmp(token, "stand", strlen("stand")) == 0)
				{
					csnzprintf(token, sizeof(token), "combat");
				}
				else if (strncmp(token, "alert", strlen("alert")) == 0)
				{
					csnzprintf(token, sizeof(token), "patrol");
				}
				else if (strncmp(token, "aim_still", strlen("aim_still")) == 0 && strncmp(token, "aim_still_up", strlen("aim_still_up")) && strncmp(token, "aim_still_down", strlen("aim_still_down")))
				{
					csnzprintf(token, sizeof(token), "aim_still_up");
				}
				else if (strncmp(token, "aim_move", strlen("aim_move")) == 0 && strncmp(token, "aim_move_up", strlen("aim_move_up")) && strncmp(token, "aim_move_down", strlen("aim_move_down")))
				{
					csnzprintf(token, sizeof(token), "aim_move_up");
				}

				if (first)
				{
					csnzappendf(new_name, sizeof(new_name), "%s", token);
				}
				else
				{
					csnzappendf(new_name, sizeof(new_name), "%s%s", separators, token);
				}
				first = false;
			}
		}

		m_name = string_id_new(new_name);
	}
}

c_animation_graph_tokens::c_animation_graph_tokens(char const *name)
{
	m_token_count = 0;
	m_transition_variant = NONE;
	set_name(name);
	build_tokens();
}

void c_animation_graph_tokens::add_default_tokens_at(unsigned long index)
{
	long count = m_token_count - index;
	long transition_index = find_token_type(_animation_token_transition);
	long type;

	if (transition_index != NONE)
	{
		count = transition_index - index;
	}
	if (animation_damage_region_from_string_id(m_tokens[index + count - 1]) != NONE)
	{
		count--;
	}
	if (m_tokens[index + count - 1] == _string_id_front
		|| m_tokens[index + count - 1] == _string_id_left
		|| m_tokens[index + count - 1] == _string_id_right
		|| m_tokens[index + count - 1] == _string_id_back)
	{
		count--;
	}

	type = get_token_type(index);
	if (type == _animation_token_damage)
	{
		insert_token(index, _string_id_any);
		insert_token(index, _string_id_any);
		insert_token(index, _string_id_any);
	}
	else if (type == _animation_token_first_person)
	{
		if (m_token_count > index + 1 && get_token(index + 1) == _string_id_dual)
		{
			m_tokens[index] = _string_id_any;
			insert_token(index + 2, _string_id_any);
		}
		else
		{
			m_tokens[index] = _string_id_any;
			insert_token(index, _string_id_any);
			insert_token(index, _string_id_any);
		}
	}
	else if (type == _animation_token_vehicle || type == _animation_token_weapon || type == _animation_token_device)
	{
		m_tokens[index] = _string_id_any;
		insert_token(index, _string_id_any);
		insert_token(index, _string_id_any);
	}
	else if (count > 1 && (type == _animation_token_none || type == _animation_token_any))
	{
		get_token_type(index + 1);

		if (count == 2)
		{
			insert_token(index + 1, _string_id_any);
			insert_token(index + 1, _string_id_any);
		}
		else if (count == 3)
		{
			insert_token(index + 2, _string_id_any);
		}
	}
}

long c_animation_graph_tokens::get_damage_region(unsigned long index) const
{
	if (index < m_token_count)
	{
		return animation_damage_region_from_string_id(m_tokens[index]);
	}

	return NONE;
}

long c_animation_graph_tokens::get_damage_direction(unsigned long index) const
{
	if (index < m_token_count)
	{
		string_id token = m_tokens[index];

		if (token == _string_id_front)
		{
			return _animation_damage_direction_front;
		}
		if (token == _string_id_left)
		{
			return _animation_damage_direction_left;
		}
		if (token == _string_id_right)
		{
			return _animation_damage_direction_right;
		}

		return token == _string_id_back ? _animation_damage_direction_back : NONE;
	}

	return NONE;
}

void c_animation_graph_tokens::add_default_tokens()
{
	add_default_tokens_at(0);
}
