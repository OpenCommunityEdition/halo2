/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/threads.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

enum
{
	k_error_message_buffer_maximum_size = 2048,
	k_maximum_error_message_length = 1024,
	k_error_subfolder_length = 128,
	k_number_of_fatal_error_callbacks = 32,

	k_file_output_buffer_size = 2048,
	k_maximum_error_report_size = 0x40000,

	k_maximum_error_file_cache_entries = 1024,
	k_error_file_cache_string_buffer_size = 32768,
	k_maximum_error_file_cache_write_timeout = 5000,

	k_maximum_errors_per_interval = 5,
	k_error_interval_milliseconds = 2000,
	k_error_reset_milliseconds = 10000
};

/* ---------- types */

struct s_error_global_data
{
	bool initialized;
	bool output_to_debug_file;
	bool display_state;
	bool recursion_lock;
	bool overflow_suppression;
	bool streaming_restricted;
	bool cache_file_output;
	bool display_to_standard_error;
	short message_buffer_size;
	char message_buffer[k_error_message_buffer_maximum_size];
	long callback_count;
	void (*callbacks[k_number_of_fatal_error_callbacks])(void);
	bool display_disabled[k_error_category_count];
	bool output_to_generic_file_disabled[k_error_category_count];
	char subfolder[k_error_subfolder_length];
	s_mutex_handle mutex;
};

/* ---------- globals */

s_error_global_data error_globals;

/* ---------- code */

void errors_overflow_suppression_enable(bool overflow_suppression)
{
	error_globals.overflow_suppression = overflow_suppression;
}
