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
	match_assert(THIS_FILE, 79, name);
	match_assert(THIS_FILE, 80, string);
	match_assert(THIS_FILE, 81, string_length>0);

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
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 103, name);
	match_assert(THIS_FILE, 104, value);

	if (writing())
	{
		write_value("bool", name, *value ? "true" : "false");
	}
	else
	{
		*value = false;
		read_value("bool", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			if (!strcmp(buffer, "true"))
			{
				*value = true;
			}
			else if (!strcmp(buffer, "false"))
			{
				*value = false;
			}
			else
			{
				report_error("serialize_bool: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_short(char const *name, short *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 142, name);
	match_assert(THIS_FILE, 143, value);

	if (writing())
	{
		write_value("short", name, csnzprintf(buffer, sizeof(buffer), "%d", *value));
	}
	else
	{
		*value = 0;
		read_value("short", name, buffer, sizeof(buffer));

		if (!error_occurred() && sscanf(buffer, "%d", value) != 1)
		{
			report_error("serialize_short: unable to read '%s' (found \"%s\")", name, buffer);
		}
	}
}

void c_serializer::serialize_long(char const *name, long *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 177, name);
	match_assert(THIS_FILE, 178, value);

	if (writing())
	{
		write_value("long", name, csnzprintf(buffer, sizeof(buffer), "%d", *value));
	}
	else
	{
		*value = 0;
		read_value("long", name, buffer, sizeof(buffer));

		if (!error_occurred() && sscanf(buffer, "%d", value) != 1)
		{
			report_error("serialize_long: unable to read '%s' (found \"%s\")", name, buffer);
		}
	}
}

void c_serializer::serialize_word(char const *name, word *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 212, name);
	match_assert(THIS_FILE, 213, value);

	if (writing())
	{
		write_value("word", name, csnzprintf(buffer, sizeof(buffer), "0x%04X", *value));
	}
	else
	{
		*value = 0;
		read_value("word", name, buffer, sizeof(buffer));

		if (!error_occurred() && sscanf(buffer, "0x%04X", value) != 1)
		{
			report_error("serialize_word: unable to read '%s' (found \"%s\")", name, buffer);
		}
	}
}

void c_serializer::serialize_dword(char const *name, dword *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 247, name);
	match_assert(THIS_FILE, 248, value);

	if (writing())
	{
		write_value("dword", name, csnzprintf(buffer, sizeof(buffer), "0x%08X", *value));
	}
	else
	{
		*value = 0;
		read_value("dword", name, buffer, sizeof(buffer));

		if (!error_occurred() && sscanf(buffer, "0x%08X", value) != 1)
		{
			report_error("serialize_dword: unable to read '%s' (found \"%s\")", name, buffer);
		}
	}
}

/* The bits behind a real give back exactly the same number. */
void c_serializer::serialize_real(char const *name, real *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 282, name);
	match_assert(THIS_FILE, 283, value);

	if (writing())
	{
		write_value("real", name, csnzprintf(buffer, sizeof(buffer), "%.10f 0x%08X", *value, *(dword *)value));
	}
	else
	{
		*value = 0.f;
		read_value("real", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			real real_value;
			dword bits;

			if (sscanf(buffer, "%f 0x%X", &real_value, &bits) == 2)
			{
				*(dword *)value = bits;
			}
			else
			{
				report_error("serialize_real: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_real_point2d(char const *name, real_point2d *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 320, name);
	match_assert(THIS_FILE, 321, value);

	if (writing())
	{
		write_value("real_point2d", name, csnzprintf(buffer, sizeof(buffer), "%.10f %.10f 0x%08X 0x%08X",
			value->x, value->y,
			*(dword *)&value->x, *(dword *)&value->y));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_point2d", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			real_point2d real_value;
			dword bits[2];

			if (sscanf(buffer, "%f %f 0x%X 0x%X",
				&real_value.x, &real_value.y,
				&bits[0], &bits[1]) == 4)
			{
				*(dword *)&value->x = bits[0];
				*(dword *)&value->y = bits[1];
			}
			else
			{
				report_error("serialize_real_point2d: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_real_point3d(char const *name, real_point3d *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 364, name);
	match_assert(THIS_FILE, 365, value);

	if (writing())
	{
		write_value("real_point3d", name, csnzprintf(buffer, sizeof(buffer), "%.10f %.10f %.10f 0x%08X 0x%08X 0x%08X",
			value->x, value->y, value->z,
			*(dword *)&value->x, *(dword *)&value->y, *(dword *)&value->z));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_point3d", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			real_point3d real_value;
			dword bits[3];

			if (sscanf(buffer, "%f %f %f 0x%X 0x%X 0x%X",
				&real_value.x, &real_value.y, &real_value.z,
				&bits[0], &bits[1], &bits[2]) == 6)
			{
				*(dword *)&value->x = bits[0];
				*(dword *)&value->y = bits[1];
				*(dword *)&value->z = bits[2];
			}
			else
			{
				report_error("serialize_real_point3d: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_real_vector3d(char const *name, real_vector3d *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 409, name);
	match_assert(THIS_FILE, 410, value);

	if (writing())
	{
		write_value("real_vector3d", name, csnzprintf(buffer, sizeof(buffer), "%.10f %.10f %.10f 0x%08X 0x%08X 0x%08X",
			value->i, value->j, value->k,
			*(dword *)&value->i, *(dword *)&value->j, *(dword *)&value->k));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_vector3d", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			real_vector3d real_value;
			dword bits[3];

			if (sscanf(buffer, "%f %f %f 0x%X 0x%X 0x%X",
				&real_value.i, &real_value.j, &real_value.k,
				&bits[0], &bits[1], &bits[2]) == 6)
			{
				*(dword *)&value->i = bits[0];
				*(dword *)&value->j = bits[1];
				*(dword *)&value->k = bits[2];
			}
			else
			{
				report_error("serialize_real_vector3d: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_real_quaternion(char const *name, real_quaternion *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 454, name);
	match_assert(THIS_FILE, 455, value);

	if (writing())
	{
		write_value("real_quaternion", name, csnzprintf(buffer, sizeof(buffer), "%.10f %.10f %.10f %.10f 0x%08X 0x%08X 0x%08X 0x%08X",
			value->v.i, value->v.j, value->v.k, value->w,
			*(dword *)&value->v.i, *(dword *)&value->v.j, *(dword *)&value->v.k, *(dword *)&value->w));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_quaternion", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			real_quaternion real_value;
			dword bits[4];

			if (sscanf(buffer, "%f %f %f %f 0x%X 0x%X 0x%X 0x%X",
				&real_value.v.i, &real_value.v.j, &real_value.v.k, &real_value.w,
				&bits[0], &bits[1], &bits[2], &bits[3]) == 8)
			{
				*(dword *)&value->v.i = bits[0];
				*(dword *)&value->v.j = bits[1];
				*(dword *)&value->v.k = bits[2];
				*(dword *)&value->w = bits[3];
			}
			else
			{
				report_error("serialize_real_quaternion: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_real_rectangle3d(char const *name, real_rectangle3d *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 500, name);
	match_assert(THIS_FILE, 501, value);

	if (writing())
	{
		write_value("real_rectangle3d", name, csnzprintf(buffer, sizeof(buffer), "%.10f %.10f %.10f / %.10f %.10f %.10f 0x%08X 0x%08X 0x%08X / 0x%08X 0x%08X 0x%08X",
			value->x0, value->y0, value->z0, value->x1, value->y1, value->z1,
			*(dword *)&value->x0, *(dword *)&value->y0, *(dword *)&value->z0, *(dword *)&value->x1, *(dword *)&value->y1, *(dword *)&value->z1));
	}
	else
	{
		csmemset(value, 0, sizeof(*value));
		read_value("real_rectangle3d", name, buffer, sizeof(buffer));

		if (!error_occurred())
		{
			real_rectangle3d real_value;
			dword bits[6];

			if (sscanf(buffer, "%f %f %f / %f %f %f 0x%X 0x%X 0x%X / 0x%X 0x%X 0x%X",
				&real_value.x0, &real_value.y0, &real_value.z0, &real_value.x1, &real_value.y1, &real_value.z1,
				&bits[0], &bits[1], &bits[2], &bits[3], &bits[4], &bits[5]) == 12)
			{
				*(dword *)&value->x0 = bits[0];
				*(dword *)&value->y0 = bits[1];
				*(dword *)&value->z0 = bits[2];
				*(dword *)&value->x1 = bits[3];
				*(dword *)&value->y1 = bits[4];
				*(dword *)&value->z1 = bits[5];
			}
			else
			{
				report_error("serialize_real_rectangle3d: unable to read '%s' (found \"%s\")", name, buffer);
			}
		}
	}
}

void c_serializer::serialize_real_plane3d(char const *name, real_plane3d *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 550, name);
	match_assert(THIS_FILE, 551, value);

	csnzprintf(buffer, sizeof(buffer), "plane3d %s", name);
	begin_block(buffer);
	serialize_real_vector3d("normal", &value->n);
	serialize_real("distance", &value->d);
	end_block(buffer);
}

void c_serializer::serialize_real_orientation(char const *name, real_orientation *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 570, name);
	match_assert(THIS_FILE, 571, value);

	csnzprintf(buffer, sizeof(buffer), "orientation %s", name);
	begin_block(buffer);
	serialize_real_quaternion("rotation", &value->rotation);
	serialize_real_point3d("translation", &value->translation);
	serialize_real("scale", &value->scale);
	end_block(buffer);
}

void c_serializer::serialize_real_matrix4x3(char const *name, real_matrix4x3 *value)
{
	char buffer[k_serializer_value_length];

	match_assert(THIS_FILE, 591, name);
	match_assert(THIS_FILE, 592, value);

	csnzprintf(buffer, sizeof(buffer), "matrix4x3 %s", name);
	begin_block(buffer);
	serialize_real("scale", &value->scale);
	serialize_real_vector3d("forward", &value->forward);
	serialize_real_vector3d("left", &value->left);
	serialize_real_vector3d("up", &value->up);
	serialize_real_point3d("position", &value->position);
	end_block(buffer);
}

void c_serializer::serialize_file_reference(char const *name, s_file_reference *value)
{
	match_assert(THIS_FILE, 612, name);
	match_assert(THIS_FILE, 613, value);

	if (writing())
	{
		char path[k_maximum_filename_length];

		file_reference_get_name(value, FLAG(_name_directory_bit) | FLAG(_name_filename_bit) | FLAG(_name_extension_bit), path);
		write_value("file_reference_type", name, file_is_directory(value) ? "directory" : "file");
		write_value("file_reference_path", name, path);
	}
	else
	{
		char type[k_maximum_filename_length];
		char path[k_maximum_filename_length];

		csstrnzcpy(path, "", sizeof(path));
		read_value("file_reference_type", name, type, sizeof(type));
		read_value("file_reference_path", name, path, sizeof(path));

		if (!error_occurred())
		{
			// both comparisons are the wrong way round, so a file reference never comes back as it was written
			if (strcmp(type, "file"))
			{
				file_reference_create_from_path(value, path, false);
			}
			else if (strcmp(type, "directory"))
			{
				file_reference_create_from_path(value, path, true);
			}
			else
			{
				report_error("serialize_file_reference: corrupt file type for '%s' (found '%s', expected file or directory)", name, type);
			}
		}
	}
}

c_file_serializer::c_file_serializer(char const *name, s_file_reference const *file, long version, bool writing) :
	c_serializer(version, writing)
{
	match_assert(THIS_FILE, 661, name);
	match_assert(THIS_FILE, 662, file);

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
	char path[k_maximum_filename_length];

	if (writing())
	{
		unsigned long error_code;

		if (file_create(&m_file) && file_open(&m_file, FLAG(_permission_write_bit), &error_code))
		{
			time_t current_time;
			char *time_string = NULL;

			if (time(&current_time))
			{
				time_string = ctime(&current_time);
			}

			m_file_open = true;
			file_printf(&m_file, "; %s - serialized version %d at %s\n", m_name, m_version, time_string);
		}
		else
		{
			report_error("c_file_serializer: unable to open file '%s' for writing", file_reference_get_fullpath(&m_file, path));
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
			report_error("c_file_serializer: unable to open file '%s' for reading", file_reference_get_fullpath(&m_file, path));
		}
	}
}

void c_file_serializer::read_value(char const *type, char const *name, char *value, unsigned long value_size)
{
	match_assert(THIS_FILE, 736, !writing());

	if (!error_occurred())
	{
		char line[k_serializer_line_length];

		if (m_parser.get_string(line, sizeof(line)))
		{
			char buffer[k_serializer_line_length];
			char *found_type = NULL;
			char *found_name = NULL;
			char *found_value = NULL;
			char *string;
			char *separator;

			csstrnzcpy(buffer, line, sizeof(buffer));

			string = buffer;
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
							report_error("c_file_serializer: tried to read %s %s with no value desired but found \"%s\"", type, name, line);
						}
					}
					else
					{
						report_error("c_file_serializer: tried to read %s but name '%s'!='%s' (found \"%s\")", type, name, found_name, line);
					}
				}
				else
				{
					report_error("c_file_serializer: tried to read value but type '%s'!='%s' (found \"%s\")", type, found_type, line);
				}
			}
			else
			{
				report_error("c_file_serializer: file corrupt reading value '%s'/'%s' (found \"%s\")", type, name, line);
			}
		}
	}
}

void c_file_serializer::write_value(char const *type, char const *name, char const *value)
{
	match_assert(THIS_FILE, 840, type);
	match_assert(THIS_FILE, 841, name);
	match_assert(THIS_FILE, 842, writing());

	if (!error_occurred())
	{
		file_printf(&m_file, "%*s%s%c %s%c %s\n", 2 * m_block_level, "", type, ':', name, ':', value ? value : "");
	}
}

void c_file_serializer::end(void)
{
	match_assert(THIS_FILE, 856, get_block_level()==0);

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
