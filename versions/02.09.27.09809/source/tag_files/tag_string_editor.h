#ifndef __TAG_STRING_EDITOR_H__
#define __TAG_STRING_EDITOR_H__
#pragma once

/* ---------- constants */

/* the id of a string field whose definition is a c_tag_string_editor, and not a list of strings */
#define TAG_STRING_EDITOR_ID 'sted'

enum e_tag_string_item_type
{
	_tag_string_item_string = 0,
	_tag_string_item_group,
	_tag_string_item_separator
};

/* ---------- types */

/* The strings that an editor offers for a field of a tag, as a tree. The names are guesses. */
class c_tag_string_editor
{
public:
	virtual void begin(long tag_index) = 0;
	virtual void end() = 0;

	/* the parent of the first level is NONE */
	virtual long get_item_count(long parent_item) = 0;
	virtual long get_item(long parent_item, long index) = 0;
	virtual long get_item_type(long item) = 0;
	virtual void get_item_string(long item, char *string, long string_size) = 0;
	virtual bool string_is_valid(char const *string) = 0;
};

#endif // __TAG_STRING_EDITOR_H__
