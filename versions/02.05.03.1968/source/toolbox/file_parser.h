#ifndef __FILE_PARSER_H__
#define __FILE_PARSER_H__
#pragma once

/* ---------- constants */

enum
{
	MAXIMUM_FILE_PARSER_STRING_LENGTH = 2048,
	MAXIMUM_FILE_PARSER_NUMBER_LENGTH = 31
};

/* ---------- classes */

/* Reads the fields of a text file, line by line. The file has to be in memory and ends with a zero; the parser writes to it. */
class file_parser
{
public:
	file_parser(char *file_data);

	bool try_to_advance_line(void);
	void get_string(char *string, short maximum_length, char delimiter);
	void get_real(real *value, char delimiter);

	bool at_end_of_line(void) const
	{
		return end_of_line;
	}

private:
	virtual void verify_tag(char *string);
	virtual void verify_char_integer(char *string);
	virtual void verify_short_integer(char *string);
	virtual void verify_long_integer(char *string);
	virtual void verify_real(char *string);

	bool end_of_file;
	bool error;
	bool end_of_line;
	char *data;
	char *line;
};

/* Remembers whether the last number was one. */
class validating_file_parser : public file_parser
{
public:
	validating_file_parser(char *file_data);

	bool last_field_valid(void) const
	{
		return valid;
	}

protected:
	virtual void verify_tag(char *string);
	virtual void verify_char_integer(char *string);
	virtual void verify_short_integer(char *string);
	virtual void verify_long_integer(char *string);
	virtual void verify_real(char *string);

private:
	bool valid;
};

#endif // __FILE_PARSER_H__
