#ifndef __UPLOAD_DEBUG_H__
#define __UPLOAD_DEBUG_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/files.h"

/* ---------- types */

/* A file of memory blocks: the block count, then the size, address and contents of each. */
class c_minidump_stream
{
public:
	c_minidump_stream(char const *stream_file_name);
	c_minidump_stream(char const *stream_file_name, long memory_block_count);
	~c_minidump_stream();
	void write_memory_block_to_stream(void const *address, long block_size);
	long get_memory_block_count();
	void *read_memory_from_stream(long *memory_block_size_out, __int64 *address_out);

private:
	bool open_stream_for_reading();
	bool open_stream_for_writing();
	bool write_stream_header();
	bool read_stream_header();

	long m_memory_block_count;
	long m_current_memory_block_index;
	void *m_current_memory_block;
	long m_current_memory_block_size;
	__int64 m_current_address;
	file_reference m_stream_file_reference;
	bool m_file_reference_initialized;
	bool m_reading_from_stream;
};

/* ---------- prototypes */

bool upload_debug_start(void);
bool upload_debug_complete(void);
bool upload_debug_get_output(char *buffer, long buffer_length);

/* ---------- globals */

extern bool suppress_upload_debug;

#endif // __UPLOAD_DEBUG_H__
