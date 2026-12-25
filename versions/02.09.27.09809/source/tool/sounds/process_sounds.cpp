/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "sound/game_sound_definitions.h"
#include "sound/sound_classes.h"
#include "sound/sound_definitions.h"
#include "tag_files/files.h"
#include "tag_files/tag_field_values.h"
#include "tag_files/tag_file_index.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "tool/sounds/import_sound_commands.h"
#include "tool/sounds/process_sounds.h"
#include "tool/tool.h"

#include <stdio.h>
#include <stdlib.h>
#include <shlwapi.h>

/* ---------- constants */

#define THIS_FILE ".\\sounds\\process_sounds.cpp"

enum e_sound_process_type
{
	_sound_process_set_gain = 0,
	_sound_process_add_gain,
	_sound_process_subtract_gain,
	_sound_process_set_maximum_distance,
	_sound_process_set_minimum_distance,
	_sound_process_set_class,
	NUMBER_OF_SOUND_PROCESS_TYPES
};

/* ---------- classes */

/* one change of a sound, with the value from the command line */
class c_sound_process
{
public:
	c_sound_process(e_sound_process_type type, char const *value)
	{
		m_type = type;

		switch (type)
		{
			case _sound_process_set_gain:
			case _sound_process_add_gain:
			case _sound_process_subtract_gain:
			case _sound_process_set_maximum_distance:
			case _sound_process_set_minimum_distance:
				m_real_value = (real)atof(value);
				break;

			case _sound_process_set_class:
				m_long_value = string_list_find(value, NUMBER_OF_SOUND_CLASSES, sound_class_names);
				match_assert(THIS_FILE, 55, m_long_value!=NONE);
				break;

			default:
				match_vassert(THIS_FILE, 59, false, "halt()");
				break;
		}
	}

	void process(s_cache_file_sound_definition *sound) const;

private:
	union
	{
		real m_real_value;
		long m_long_value;
	};
	e_sound_process_type m_type;
};

/* ---------- prototypes */

void tag_groups_unload_all(void);
static void process_sounds(c_sound_process const *sound_process, char const *directory, char const *path_specification);

/* ---------- globals */

static char const *g_sound_process_names[NUMBER_OF_SOUND_PROCESS_TYPES] =
{
	"gain=",
	"gain+",
	"gain-",
	"maximum-distance",
	"minimum-distance"
};

/* ---------- public code */

/* arguments: directory of the tags, specification of the names, sound class */
void set_sound_class(char **arguments)
{
	if (string_list_find(arguments[2], NUMBER_OF_SOUND_CLASSES, sound_class_names) != NONE)
	{
		c_sound_process sound_process(_sound_process_set_class, arguments[2]);

		process_sounds(&sound_process, arguments[0], arguments[1]);
	}
	else
	{
		error(_error_silent, "### ERROR: sounds must be one of these types:");

		for (long class_index = 0; class_index < NUMBER_OF_SOUND_CLASSES; class_index++)
		{
			if (sound_class_names[class_index][0])
			{
				error(_error_silent, "  %s", sound_class_names[class_index]);
			}
		}
	}
}

/* arguments: directory of the tags, specification of the names, name of the process, value */
void process_sound_tags(char **arguments)
{
	short type = (short)string_list_find(arguments[2], NUMBER_OF_SOUND_PROCESS_TYPES, g_sound_process_names);

	if (type != NONE)
	{
		c_sound_process sound_process((e_sound_process_type)type, arguments[3]);

		process_sounds(&sound_process, arguments[0], arguments[1]);
	}
	else
	{
		printf("valid operations are:\r\n");

		for (long index = 0; index < NUMBER_OF_SOUND_PROCESS_TYPES; index++)
		{
			printf("%s\r\n", g_sound_process_names[index]);
		}
	}
}

void c_sound_process::process(s_cache_file_sound_definition *sound) const
{
	switch (m_type)
	{
		case _sound_process_set_gain:
		{
			real_decibel gain = convert_real_to_decibels_direct(m_real_value);
			real_decibel old_gain = sound->playback.gain_base_db;

			sound->playback.gain_base_db = pin_gain_db(gain);
			printf("gain: %.1f=>%.1f", old_gain, sound->playback.gain_base_db);
			break;
		}

		case _sound_process_add_gain:
		{
			real_decibel gain = convert_real_to_decibels_direct(m_real_value);
			real_decibel old_gain = sound->playback.gain_base_db;

			sound->playback.gain_base_db = pin_gain_db(gain + old_gain);
			printf("gain: %.1f=>%.1f", old_gain, sound->playback.gain_base_db);
			break;
		}

		case _sound_process_subtract_gain:
		{
			real_decibel gain = convert_real_to_decibels_direct(-m_real_value);
			real_decibel old_gain = sound->playback.gain_base_db;

			sound->playback.gain_base_db = pin_gain_db(gain + old_gain);
			printf("gain: %.1f=>%.1f", old_gain, sound->playback.gain_base_db);
			break;
		}

		case _sound_process_set_maximum_distance:
		{
			real old_distance = sound->playback.maximum_distance;

			sound->playback.maximum_distance = MAX(m_real_value, 0.0f);
			printf("maximum distance: %.1f=>%.1f", old_distance, sound->playback.maximum_distance);
			break;
		}

		case _sound_process_set_minimum_distance:
		{
			real old_distance = sound->playback.minimum_distance;

			sound->playback.minimum_distance = MAX(m_real_value, 0.0f);
			printf("minimum distance: %.1f=>%.1f", old_distance, sound->playback.minimum_distance);
			break;
		}

		case _sound_process_set_class:
		{
			short class_index = (short)m_long_value;
			short old_class_index = sound->class_index;

			sound->class_index = (char)class_index;
			printf("sound class: %s=>%s", sound_class_names[old_class_index], sound_class_names[class_index]);
			break;
		}

		default:
			match_vassert(THIS_FILE, 127, false, "halt()");
			break;
	}
}

/* ---------- private code */

static void process_sounds(c_sound_process const *sound_process, char const *directory, char const *path_specification)
{
	printf("i'm jason! just a minute while I suck... ");

	void *tag_file_index = tag_file_index_build(NULL, NULL, directory, false);

	printf("that's better.\r\n");

	if (tag_file_index)
	{
		tag_file_index_iterator iterator;
		tag_file_index_file file;

		tag_file_index_iterator_new(&iterator, tag_file_index, SOUND_DEFINITION_TAG, NULL, false);

		while (tag_file_index_iterator_next(&iterator, &file))
		{
			if (PathMatchSpecA(file.name, path_specification) || csstristr(file.name, path_specification))
			{
				long tag_index = tag_load(SOUND_DEFINITION_TAG, file.name, FLAG(0) | FLAG(1) | FLAG(2));

				if (tag_index != NONE)
				{
					printf("%s: ", file.name);

					if (tool_can_save_tag(tag_index, true))
					{
						sound_process->process(sound_definition_get(tag_index));
						tag_save(tag_index);
					}
					else
					{
						printf("NOT CHECKED OUT");
					}

					printf("\r\n");
					tag_unload(tag_index);
					tag_groups_unload_all();
					string_id_reset();
				}
			}
		}
	}
}
