/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/serialize.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* ---------- constants */

#define THIS_FILE ".\\serialize.cpp"

/* ---------- code */

void __cdecl c_serializer::report_error(char const *format, ...)
{
	char buffer[k_serializer_value_length];
	va_list arguments;

	va_start(arguments, format);
	cvsnzprintf(buffer, sizeof(buffer), format, arguments);
	va_end(arguments);

	error(_error_silent, "%s", buffer);
	m_error_occurred = true;
}

void c_serializer::begin_block(char const *name)
{
	if (writing())
	{
		write_value("begin-block", name, NULL);
	}
	else
	{
		read_value("begin-block", name, NULL, 0);
	}

	m_block_level++;
}

void c_serializer::end_block(char const *name)
{
	m_block_level--;

	if (writing())
	{
		write_value("end-block", name, NULL);
	}
	else
	{
		read_value("end-block", name, NULL, 0);
	}
}

void c_serializer::serialize_string(char const *name, char *string, long string_length)
{
	match_assert(THIS_FILE, 96, name);
	match_assert(THIS_FILE, 97, string);
	match_assert(THIS_FILE, 98, string_length>0);

	if (writing())
	{
		write_value("string", name, string);
	}
	else
	{
		csstrnzcpy(string, "", string_length);
		read_value("string", name, string, string_length);
	}
}

void c_serializer::serialize_bool(char const *name, bool *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 120, name);
	match_assert(THIS_FILE, 121, value);

	if (writing())
	{
		write_value("bool", name, *value ? "true" : "false");
	}
	else
	{
		*value = false;
		read_value("bool", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			if (!strcmp(textbuf, "true"))
			{
				*value = true;
			}
			else if (!strcmp(textbuf, "false"))
			{
				*value = false;
			}
			else
			{
				report_error("serialize_bool: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_short(char const *name, short *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 159, name);
	match_assert(THIS_FILE, 160, value);

	if (writing())
	{
		write_value("short", name, csnzprintf(textbuf, sizeof(textbuf), "%d", *value));
	}
	else
	{
		*value = 0;
		read_value("short", name, textbuf, sizeof(textbuf));

		if (!error_occurred() && sscanf(textbuf, "%d", value) != 1)
		{
			report_error("serialize_short: unable to read '%s' (found \"%s\")", name, textbuf);
		}
	}
}

void c_serializer::serialize_long(char const *name, long *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 194, name);
	match_assert(THIS_FILE, 195, value);

	if (writing())
	{
		write_value("long", name, csnzprintf(textbuf, sizeof(textbuf), "%d", *value));
	}
	else
	{
		*value = 0;
		read_value("long", name, textbuf, sizeof(textbuf));

		if (!error_occurred() && sscanf(textbuf, "%d", value) != 1)
		{
			report_error("serialize_long: unable to read '%s' (found \"%s\")", name, textbuf);
		}
	}
}

void c_serializer::serialize_word(char const *name, word *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 229, name);
	match_assert(THIS_FILE, 230, value);

	if (writing())
	{
		write_value("word", name, csnzprintf(textbuf, sizeof(textbuf), "0x%04X", *value));
	}
	else
	{
		*value = 0;
		read_value("word", name, textbuf, sizeof(textbuf));

		if (!error_occurred() && sscanf(textbuf, "0x%04X", value) != 1)
		{
			report_error("serialize_word: unable to read '%s' (found \"%s\")", name, textbuf);
		}
	}
}

void c_serializer::serialize_dword(char const *name, dword *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 264, name);
	match_assert(THIS_FILE, 265, value);

	if (writing())
	{
		write_value("dword", name, csnzprintf(textbuf, sizeof(textbuf), "0x%08X", *value));
	}
	else
	{
		*value = 0;
		read_value("dword", name, textbuf, sizeof(textbuf));

		if (!error_occurred() && sscanf(textbuf, "0x%08X", value) != 1)
		{
			report_error("serialize_dword: unable to read '%s' (found \"%s\")", name, textbuf);
		}
	}
}

/* The bits behind a real give back exactly the same number. */
void c_serializer::serialize_real(char const *name, real *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 299, name);
	match_assert(THIS_FILE, 300, value);

	if (writing())
	{
		write_value("real", name, csnzprintf(textbuf, sizeof(textbuf), "%.10f 0x%08X", *value, *(dword *)value));
	}
	else
	{
		*value = 0.f;
		read_value("real", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			real dummy_real;
			dword hex_value;

			if (sscanf(textbuf, "%f 0x%X", &dummy_real, &hex_value) == 2)
			{
				*(dword *)value = hex_value;
			}
			else
			{
				report_error("serialize_real: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_real_point2d(char const *name, real_point2d *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 337, name);
	match_assert(THIS_FILE, 338, value);

	if (writing())
	{
		write_value("real_point2d", name, csnzprintf(textbuf, sizeof(textbuf), "%.10f %.10f 0x%08X 0x%08X",
			value->x, value->y,
			*(dword *)&value->x, *(dword *)&value->y));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_point2d", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			real_point2d dummy_real_point2d;
			dword hex_values[2];

			if (sscanf(textbuf, "%f %f 0x%X 0x%X",
				&dummy_real_point2d.x, &dummy_real_point2d.y,
				&hex_values[0], &hex_values[1]) == 4)
			{
				*(dword *)&value->x = hex_values[0];
				*(dword *)&value->y = hex_values[1];
			}
			else
			{
				report_error("serialize_real_point2d: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_real_point3d(char const *name, real_point3d *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 381, name);
	match_assert(THIS_FILE, 382, value);

	if (writing())
	{
		write_value("real_point3d", name, csnzprintf(textbuf, sizeof(textbuf), "%.10f %.10f %.10f 0x%08X 0x%08X 0x%08X",
			value->x, value->y, value->z,
			*(dword *)&value->x, *(dword *)&value->y, *(dword *)&value->z));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_point3d", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			real_point3d dummy_real_point3d;
			dword hex_values[3];

			if (sscanf(textbuf, "%f %f %f 0x%X 0x%X 0x%X",
				&dummy_real_point3d.x, &dummy_real_point3d.y, &dummy_real_point3d.z,
				&hex_values[0], &hex_values[1], &hex_values[2]) == 6)
			{
				*(dword *)&value->x = hex_values[0];
				*(dword *)&value->y = hex_values[1];
				*(dword *)&value->z = hex_values[2];
			}
			else
			{
				report_error("serialize_real_point3d: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_real_vector3d(char const *name, real_vector3d *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 426, name);
	match_assert(THIS_FILE, 427, value);

	if (writing())
	{
		write_value("real_vector3d", name, csnzprintf(textbuf, sizeof(textbuf), "%.10f %.10f %.10f 0x%08X 0x%08X 0x%08X",
			value->i, value->j, value->k,
			*(dword *)&value->i, *(dword *)&value->j, *(dword *)&value->k));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_vector3d", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			real_vector3d dummy_real_vector3d;
			dword hex_values[3];

			if (sscanf(textbuf, "%f %f %f 0x%X 0x%X 0x%X",
				&dummy_real_vector3d.i, &dummy_real_vector3d.j, &dummy_real_vector3d.k,
				&hex_values[0], &hex_values[1], &hex_values[2]) == 6)
			{
				*(dword *)&value->i = hex_values[0];
				*(dword *)&value->j = hex_values[1];
				*(dword *)&value->k = hex_values[2];
			}
			else
			{
				report_error("serialize_real_vector3d: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_real_quaternion(char const *name, real_quaternion *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 471, name);
	match_assert(THIS_FILE, 472, value);

	if (writing())
	{
		write_value("real_quaternion", name, csnzprintf(textbuf, sizeof(textbuf), "%.10f %.10f %.10f %.10f 0x%08X 0x%08X 0x%08X 0x%08X",
			value->v.i, value->v.j, value->v.k, value->w,
			*(dword *)&value->v.i, *(dword *)&value->v.j, *(dword *)&value->v.k, *(dword *)&value->w));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_quaternion", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			real_quaternion dummy_real_quaternion;
			dword hex_values[4];

			if (sscanf(textbuf, "%f %f %f %f 0x%X 0x%X 0x%X 0x%X",
				&dummy_real_quaternion.v.i, &dummy_real_quaternion.v.j, &dummy_real_quaternion.v.k, &dummy_real_quaternion.w,
				&hex_values[0], &hex_values[1], &hex_values[2], &hex_values[3]) == 8)
			{
				*(dword *)&value->v.i = hex_values[0];
				*(dword *)&value->v.j = hex_values[1];
				*(dword *)&value->v.k = hex_values[2];
				*(dword *)&value->w = hex_values[3];
			}
			else
			{
				report_error("serialize_real_quaternion: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_real_rectangle3d(char const *name, real_rectangle3d *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 517, name);
	match_assert(THIS_FILE, 518, value);

	if (writing())
	{
		write_value("real_rectangle3d", name, csnzprintf(textbuf, sizeof(textbuf), "%.10f %.10f %.10f / %.10f %.10f %.10f 0x%08X 0x%08X 0x%08X / 0x%08X 0x%08X 0x%08X",
			value->x0, value->y0, value->z0, value->x1, value->y1, value->z1,
			*(dword *)&value->x0, *(dword *)&value->y0, *(dword *)&value->z0, *(dword *)&value->x1, *(dword *)&value->y1, *(dword *)&value->z1));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_rectangle3d", name, textbuf, sizeof(textbuf));

		if (!error_occurred())
		{
			real_rectangle3d dummy_real_rectangle3d;
			dword hex_values[6];

			if (sscanf(textbuf, "%f %f %f / %f %f %f 0x%X 0x%X 0x%X / 0x%X 0x%X 0x%X",
				&dummy_real_rectangle3d.x0, &dummy_real_rectangle3d.y0, &dummy_real_rectangle3d.z0, &dummy_real_rectangle3d.x1, &dummy_real_rectangle3d.y1, &dummy_real_rectangle3d.z1,
				&hex_values[0], &hex_values[1], &hex_values[2], &hex_values[3], &hex_values[4], &hex_values[5]) == 12)
			{
				*(dword *)&value->x0 = hex_values[0];
				*(dword *)&value->y0 = hex_values[1];
				*(dword *)&value->z0 = hex_values[2];
				*(dword *)&value->x1 = hex_values[3];
				*(dword *)&value->y1 = hex_values[4];
				*(dword *)&value->z1 = hex_values[5];
			}
			else
			{
				report_error("serialize_real_rectangle3d: unable to read '%s' (found \"%s\")", name, textbuf);
			}
		}
	}
}

void c_serializer::serialize_real_plane3d(char const *name, real_plane3d *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 567, name);
	match_assert(THIS_FILE, 568, value);

	csnzprintf(textbuf, sizeof(textbuf), "plane3d %s", name);
	begin_block(textbuf);
	serialize_real_vector3d("normal", &value->n);
	serialize_real("distance", &value->d);
	end_block(textbuf);
}

void c_serializer::serialize_real_orientation(char const *name, real_orientation *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 587, name);
	match_assert(THIS_FILE, 588, value);

	csnzprintf(textbuf, sizeof(textbuf), "orientation %s", name);
	begin_block(textbuf);
	serialize_real_quaternion("rotation", &value->rotation);
	serialize_real_point3d("translation", &value->translation);
	serialize_real("scale", &value->scale);
	end_block(textbuf);
}

void c_serializer::serialize_real_matrix4x3(char const *name, real_matrix4x3 *value)
{
	char textbuf[k_serializer_value_length];

	match_assert(THIS_FILE, 608, name);
	match_assert(THIS_FILE, 609, value);

	csnzprintf(textbuf, sizeof(textbuf), "matrix4x3 %s", name);
	begin_block(textbuf);
	serialize_real("scale", &value->scale);
	serialize_real_vector3d("forward", &value->forward);
	serialize_real_vector3d("left", &value->left);
	serialize_real_vector3d("up", &value->up);
	serialize_real_point3d("position", &value->position);
	end_block(textbuf);
}

void c_serializer::serialize_file_reference(char const *name, s_file_reference *value)
{
	match_assert(THIS_FILE, 629, name);
	match_assert(THIS_FILE, 630, value);

	if (writing())
	{
		char path[k_maximum_filename_length];

		file_reference_get_name(value, FLAG(_name_directory_bit) | FLAG(_name_filename_bit) | FLAG(_name_extension_bit), path);
		write_value("file_reference_type", name, file_is_directory(value) ? "directory" : "file");
		write_value("file_reference_path", name, path);
	}
	else
	{
		char typebuf[k_maximum_filename_length];
		char path[k_maximum_filename_length];

		csstrnzcpy(path, "", sizeof(path));
		read_value("file_reference_type", name, typebuf, sizeof(typebuf));
		read_value("file_reference_path", name, path, sizeof(path));

		if (!error_occurred())
		{
			// both comparisons are the wrong way round, so a file reference never comes back as it was written
			if (strcmp(typebuf, "file"))
			{
				file_reference_create_from_path(value, path, false);
			}
			else if (strcmp(typebuf, "directory"))
			{
				file_reference_create_from_path(value, path, true);
			}
			else
			{
				report_error("serialize_file_reference: corrupt file type for '%s' (found '%s', expected file or directory)", name, typebuf);
			}
		}
	}
}

c_file_serializer::c_file_serializer(char const *name, s_file_reference const *file, long version, bool writing) :
	c_serializer(version, writing)
{
	match_assert(THIS_FILE, 688, name);
	match_assert(THIS_FILE, 689, file);

	csstrnzcpy(m_name, name, sizeof(m_name));
	file_reference_copy(&m_file, file);
	m_file_open = false;
	m_file_data = NULL;
	m_file_size = 0;
}

c_file_serializer::~c_file_serializer(void)
{
}

void c_file_serializer::begin(void)
{
	char filename[k_maximum_filename_length];

	if (writing())
	{
		unsigned long file_error;

		if (file_create(&m_file) && file_open(&m_file, FLAG(_permission_write_bit), &file_error))
		{
			time_t time_value;
			char *date_string = NULL;

			if (time(&time_value))
			{
				date_string = ctime(&time_value);
			}

			m_file_open = true;
			file_printf(&m_file, "; %s - serialized version %d at %s\n", m_name, m_version, date_string);
		}
		else
		{
			report_error("c_file_serializer: unable to open file '%s' for writing", file_reference_get_fullpath(&m_file, filename));
		}
	}
	else
	{
		m_file_data = (char *)file_read_into_memory(&m_file, &m_file_size);

		if (m_file_data)
		{
			m_file_data[m_file_size - 1] = '\0';
			m_parser.set_text(m_file_data);
		}
		else
		{
			report_error("c_file_serializer: unable to open file '%s' for reading", file_reference_get_fullpath(&m_file, filename));
		}
	}
}

void c_file_serializer::read_value(char const *type, char const *name, char *value, unsigned long value_size)
{
	match_assert(THIS_FILE, 763, !writing());

	if (!error_occurred())
	{
		char textbuf[k_serializer_line_length];

		if (m_parser.get_string(textbuf, sizeof(textbuf)))
		{
			char parsebuf[k_serializer_line_length];
			char *found_type = NULL;
			char *found_name = NULL;
			char *found_value = NULL;
			char *string;
			char *separator;

			csstrnzcpy(parsebuf, textbuf, sizeof(parsebuf));

			string = parsebuf;
			while (*string && isspace(*string))
			{
				string++;
			}

			found_type = string;
			separator = strchr(string, ':');
			if (separator)
			{
				string = separator + 1;
				*separator = '\0';
				while (*string && isspace(*string))
				{
					string++;
				}

				found_name = string;
				separator = strchr(string, ':');
				if (separator)
				{
					string = separator + 1;
					*separator = '\0';
					while (*string && isspace(*string))
					{
						string++;
					}

					found_value = string;
				}
			}

			if (found_name && found_type && found_value)
			{
				if (!strcmp(found_type, type))
				{
					if (!strcmp(found_name, name))
					{
						if (value)
						{
							csstrnzcpy(value, found_value, value_size);
						}
						else if (strcmp(found_value, ""))
						{
							report_error("c_file_serializer: tried to read %s %s with no value desired but found \"%s\"", type, name, textbuf);
						}
					}
					else
					{
						report_error("c_file_serializer: tried to read %s but name '%s'!='%s' (found \"%s\")", type, name, found_name, textbuf);
					}
				}
				else
				{
					report_error("c_file_serializer: tried to read value but type '%s'!='%s' (found \"%s\")", type, found_type, textbuf);
				}
			}
			else
			{
				report_error("c_file_serializer: file corrupt reading value '%s'/'%s' (found \"%s\")", type, name, textbuf);
			}
		}
	}
}

void c_file_serializer::write_value(char const *type, char const *name, char const *value)
{
	match_assert(THIS_FILE, 867, type);
	match_assert(THIS_FILE, 868, name);
	match_assert(THIS_FILE, 869, writing());

	if (!error_occurred())
	{
		file_printf(&m_file, "%*s%s%c %s%c %s\n", 2 * m_block_level, "", type, ':', name, ':', value ? value : "");
	}
}

void c_file_serializer::end(void)
{
	match_assert(THIS_FILE, 883, get_block_level()==0);

	if (m_file_open)
	{
		if (writing())
		{
			file_printf(&m_file, "\n; EOF\n");
		}

		file_close(&m_file);
		m_file_open = false;
	}

	if (m_file_data)
	{
		debug_free(m_file_data, THIS_FILE, 871);
		m_file_data = NULL;
	}

	m_file_size = 0;
}
