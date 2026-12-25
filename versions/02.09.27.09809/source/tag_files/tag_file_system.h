#ifndef __TAG_FILE_SYSTEM_H__
#define __TAG_FILE_SYSTEM_H__
#pragma once

/* ---------- types */

class c_persist_stream;

/* What stands before the index in the file of a tag file system; its members are not known yet. */
struct s_tag_file_system_header
{
	long unknown[6];
};

/* ---------- prototypes */

bool tag_file_system_read_index(c_persist_stream *persist_stream, s_tag_file_system_header *header, void **out_tag_file_index);

#endif // __TAG_FILE_SYSTEM_H__
