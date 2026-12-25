/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_windows.h"
#include "cseries/debug_memory.h"
#include "memory/crc.h"
#include "memory/hashtable.h"
#include <xtl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

#define HEAP_DUMP_FILENAME "d:\\heap_dump.txt"

enum
{
	DEBUG_MEMORY_GLOBALS_SIGNATURE = 'SAFT',
	POINTER_HEADER_SIGNATURE = '--->',
	POINTER_TRAILER_SIGNATURE = '<---',
	POINTER_FREED_SIGNATURE = '<BAD',

	k_maximum_pointer_size = 0x20000000,
	k_maximum_alignment_bits = 12,
	k_maximum_files_with_pointers = 512,

	k_maximum_nonheap_resources = 0x3000,
	k_nonheap_table_bucket_count = 2 * k_maximum_nonheap_resources,
	k_maximum_constant_string_count = 0x4000,
	k_maximum_constant_string_size = 0x20000,
	k_emergency_reserve_size = 0x80000,

	k_memory_status_warning_difference = 0x4000,

	k_allocated_memory_fill = 0xCD,
	k_freed_memory_fill = 0xDD
};

/* ---------- types */

struct s_pointer_header
{
	unsigned long signature;
	s_pointer_header *next;
	s_pointer_header *previous;
	unsigned int size;
	long offset;
	long identifier;
	char const *source_file;
	long source_line;
	char const *type;
	char const *subtype;
	char const *name;
	void const *nonheap_resource;
	bool free_on_exit;
	unsigned long unused[2];
	unsigned long checksum;
};

struct s_debug_memory_globals
{
	unsigned long header_signature;
	long current_heap_size;
	long current_nonheap_size;
	long largest_heap_size;
	long largest_nonheap_size;
	s_pointer_header *header_queue;
	s_pointer_header *valid_header_range_bottom;
	s_pointer_header *valid_header_range_top;
	long identifier;
	bool heap_dumped;
	bool initialized_for_exit;
	long debug_allocation_identifier;
	long debug_free_identifier;
	void *emergency_reserve;
	unsigned long trailer_signature;
};

struct s_debug_source_file_data
{
	char const *name;
	long total_count;
	long total_size;
	long heap_count;
	long heap_size;
	long nonheap_count;
	long nonheap_size;
	unsigned long minimum_size;
	unsigned long maximum_size;
};

struct s_xbox_memory_globals
{
	char const *consumer;
	char const *source_file;
	long source_line;
};

/* ---------- prototypes */

void check_debug_memory_globals(char const *source_file, long source_line); // static, not matched yet
void debug_initialize_memory(void *pointer, long fill, unsigned int size);
void check_header(s_pointer_header *header, char const *source_file, long source_line); // static, not matched yet
void check_pointer(void *pointer, char const *source_file, long source_line); // static, not matched yet
char const *strip_source_directory(char const *source_file);
unsigned long checksum_header(s_pointer_header *header);
void debug_dump_memory_erase_file(void);
int compare_files_by_total_size(void const *elem0, void const *elem1);
char const *xbox_allocator_type(unsigned long allocator_id, unsigned long object_type);

/* ---------- globals */

static s_debug_memory_globals debug_memory_globals =
{
	DEBUG_MEMORY_GLOBALS_SIGNATURE,
	0,
	0,
	0,
	0,
	NULL,
	NULL,
	NULL,
	0,
	false,
	false,
	NONE,
	NONE,
	NULL,
	DEBUG_MEMORY_GLOBALS_SIGNATURE
};

static c_hash_table<s_pointer_header *, void> g_nonheap_table;
s_xbox_memory_globals xbox_memory_globals = { "", "", 0 };

/* ---------- code */

void debug_initialize_memory(void *pointer, long fill, unsigned int size) // static, but nothing calls it yet
{
	csmemset(pointer, fill, size);
}

bool debug_pointer_valid(void *pointer)
{
	s_pointer_header *header = (s_pointer_header *)pointer - 1;
	bool valid = false;

	if (debug_memory_globals.header_queue &&
		header >= debug_memory_globals.valid_header_range_bottom &&
		header <= debug_memory_globals.valid_header_range_top &&
		header->signature == POINTER_HEADER_SIGNATURE)
	{
		valid = true;
	}

	return valid;
}

void debug_begin_tracking_nonheap_allocation(s_system_memory_information *initial_memory)
{
	system_memory_information_get(initial_memory);
}

char const *strip_source_directory(char const *source_file) // static, but nothing calls it yet
{
	if (source_file)
	{
		char const *separator = strstr(source_file, "source\\");

		if (separator)
		{
			source_file = separator + strlen("source\\");
		}
	}

	return source_file;
}

unsigned long checksum_header(s_pointer_header *header) // static, but nothing calls it yet
{
	unsigned long checksum;

	crc_new(&checksum);
	crc_checksum_buffer(&checksum, header, offsetof(s_pointer_header, checksum));

	return checksum;
}

void debug_check_memory(char const *source_file, long source_line)
{
	check_debug_memory_globals(source_file, source_line);

	for (s_pointer_header *header = debug_memory_globals.header_queue; header; header = header->next)
	{
		check_header(header, source_file, source_line);
		check_pointer(header + 1, source_file, source_line);
	}
}

void debug_dump_memory(void)
{
	debug_dump_memory_for_file(NULL);
}

void debug_dump_memory_for_file(char const *source_file_substring);

void debug_dump_memory_erase_file(void) // static, but nothing calls it yet
{
	FILE *dump_file = fopen(HEAP_DUMP_FILENAME, "w");

	if (dump_file)
	{
		fclose(dump_file);
	}
}

int compare_files_by_total_size(void const *elem0, void const *elem1) // static, but nothing calls it yet
{
	s_debug_source_file_data const *row0 = (s_debug_source_file_data const *)elem0;
	s_debug_source_file_data const *row1 = (s_debug_source_file_data const *)elem1;

	return row1->total_size - row0->total_size;
}

void debug_xbox_memory_consumer(char const *consumer, char const *source_file, long source_line)
{
	xbox_memory_globals.consumer = consumer;
	xbox_memory_globals.source_file = source_file;
	xbox_memory_globals.source_line = source_line;
}

char const *xbox_allocator_type(unsigned long allocator_id, unsigned long object_type) // static, but nothing calls it yet
{
	char const *type = "<unknown xmemory-alloc>";

	switch (allocator_id)
	{
	case eXALLOCAllocatorId_D3D8:
		type = "D3D8";
		break;

	case eXALLOCAllocatorId_D3DX8:
		type = "D3DX8";
		break;

	case eXALLOCAllocatorId_DSOUND:
		type = "DSOUND";
		break;

	case eXALLOCAllocatorId_XAPI:
		type = "XAPI";
		break;

	case eXALLOCAllocatorId_XACT:
		type = "XACT";
		break;

	case eXALLOCAllocatorId_XBOXKERNEL:
		type = "XBOXKERNEL";
		break;

	case eXALLOCAllocatorId_XBDM:
		type = "XBDM";
		break;

	case eXALLOCAllocatorId_XGRAPHICS:
		type = "XGRAPHICS";
		break;

	case eXALLOCAllocatorId_XONLINE:
		type = "XONLINE";
		break;

	case eXALLOCAllocatorId_XVOICE:
		type = "XVOICE";
		break;

	case eXALLOCAllocatorId_XHV:
		type = "XHV";
		break;

	case eXALLOCAllocatorId_USB:
		type = "USB";
		break;

	case eXALLOCAllocatorId_XMV:
		type = "XMV";
		break;

	case eXALLOCAllocatorId_SHADERCOMPILER:
		type = "shader compiler";
		break;
	}

	return type;
}

unsigned long XMemSize_Internal(void *pointer, unsigned long allocation_attributes)
{
	unsigned long size = XMemSizeDefault(pointer, allocation_attributes);

	return size;
}
