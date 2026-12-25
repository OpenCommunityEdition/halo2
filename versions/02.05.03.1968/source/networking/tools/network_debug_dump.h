#ifndef __NETWORK_DEBUG_DUMP_H__
#define __NETWORK_DEBUG_DUMP_H__
#pragma once

/* ---------- forward declarations */

struct file_reference;

/* ---------- prototypes */

void netdebug_upload_file(char const *, char const *, void (*)(void *), void *);
inline char *file_reference_get_filename(file_reference const *reference, char *name);
bool netdebug_initialize(char const *title_string, char const *build_identifier_string, char const *system_identifier_string);
void netdebug_dispose(void);

/* ---------- inline functions */

inline char *file_reference_get_filename(
	file_reference const *reference,
	char *name)
{
	return file_reference_get_name(reference, FLAG(_name_filename_bit) | FLAG(_name_extension_bit), name);
}

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void netdebug_report_string(char *, char *, void (*)(void *), void *, char *, ...);
void netdebug_submit_sql_query(char *, char *, void (*)(void *), void *);

#endif // __NETWORK_DEBUG_DUMP_H__
