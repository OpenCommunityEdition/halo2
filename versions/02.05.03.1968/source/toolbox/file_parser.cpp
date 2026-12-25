/* ---------- headers */

#include "cseries/cseries.h"
#include "toolbox/file_parser.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\toolbox\\file_parser.cpp"

/* ---------- code */

file_parser::file_parser(char *file_data)
{
	data = file_data;
	line = NULL;
	end_of_file = false;
	error = false;
	end_of_line = false;
}

bool file_parser::try_to_advance_line(void)
{
	match_assert(THIS_FILE, 30, data);

	line = NULL;
	end_of_line = false;

	if (!end_of_file)
	{
		while (isspace(*data))
		{
			data++;
		}

		if (*data)
		{
			line = data;

			while (*data && *data != '\n' && *data != '\r')
			{
				data++;
			}

			if (*data)
			{
				*data = 0;
				data++;

				while (*data == '\n' || *data == '\r')
				{
					data++;
				}
			}
		}
	}

	return line != NULL;
}

void file_parser::get_string(char *string, short maximum_length, char delimiter)
{
	if (line)
	{
		char *end = strchr(line, delimiter);

		if (end)
		{
			*end = 0;
		}

		csstrnzcpy(string, line, maximum_length + 1);

		if (end)
		{
			line = end + 1;
			end_of_line = false;
		}
		else
		{
			end_of_line = true;
			line += strlen(line);
		}
	}
	else
	{
		csstrnzcpy(string, "", maximum_length + 1);
	}
}

validating_file_parser::validating_file_parser(char *file_data) :
	file_parser(file_data)
{
}

void validating_file_parser::verify_tag(char *string)
{
	valid = true;
}

void validating_file_parser::verify_char_integer(char *string)
{
	char *end;
	long length = strlen(string);
	long value = strtol(string, &end, 10);

	valid = length && end - string >= length && value >= CHAR_MIN && value <= CHAR_MAX;
}

void validating_file_parser::verify_short_integer(char *string)
{
	char *end;
	long length = strlen(string);
	long value = strtol(string, &end, 10);

	valid = length && end - string >= length && value >= SHRT_MIN && value <= SHRT_MAX;
}

void validating_file_parser::verify_long_integer(char *string)
{
	char *end;
	long length = strlen(string);

	strtol(string, &end, 10);
	valid = length && end - string >= length;
}

void validating_file_parser::verify_real(char *string)
{
	char *end;
	long length = strlen(string);

	strtod(string, &end);
	valid = length && end - string >= length;
}

void file_parser::get_real(real *value, char delimiter)
{
	char string[MAXIMUM_FILE_PARSER_STRING_LENGTH];

	get_string(string, MAXIMUM_FILE_PARSER_NUMBER_LENGTH, delimiter);
	verify_real(string);
	*value = (real)atof(string);
}

void file_parser::verify_char_integer(char *string)
{
}

void file_parser::verify_long_integer(char *string)
{
}

void file_parser::verify_real(char *string)
{
}

void file_parser::verify_short_integer(char *string)
{
}

void file_parser::verify_tag(char *string)
{
}
