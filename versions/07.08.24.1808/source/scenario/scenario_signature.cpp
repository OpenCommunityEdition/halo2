/* ---------- headers */

#include "cseries/cseries.h"

#include <windows.h>

/* ---------- prototypes */

/* The game checks the signature of a scenario, the tools do not: here the functions are empty. The names come from the script functions of 2004 where they have one;
   the names of the file and of the first eight functions are guesses, as are the types of their parameters. */
template<typename t_type>
void signature_parameter_unused(t_type const &parameter);

void scenario_signature_initialize(void);
HANDLE scenario_signature_open(wchar_t const *scenario_path);
void scenario_signature_close(HANDLE file);
bool scenario_signature_read(wchar_t const *scenario_path, void *signature);
bool scenario_signature_exists(wchar_t const *scenario_path);
bool scenario_signature_write(wchar_t const *scenario_path, void const *signature);
bool scenario_signature_is_valid(void);
bool scenario_name_is_valid(void);
void scenario_dump_scenario_signature_enable(void);
void scenario_force_signature_failure_enable(void);
void scenario_force_name_failure_enable(void);
void scenario_ignore_failures_enable(void);
void scenario_dump_scenario_signature_disable(void);
void scenario_force_signature_failure_disable(void);
void scenario_force_name_failure_disable(void);
void scenario_ignore_failures_disable(void);

/* ---------- globals */

static bool scenario_dump_scenario_signature = true;
static bool scenario_force_signature_failure = false;
static bool scenario_force_name_failure = false;
static bool scenario_ignore_failures = false;

/* ---------- code */

void scenario_signature_initialize(void)
{
}

HANDLE scenario_signature_open(wchar_t const *scenario_path)
{
	signature_parameter_unused(scenario_path);

	return INVALID_HANDLE_VALUE;
}

void scenario_signature_close(HANDLE file)
{
	if (file != INVALID_HANDLE_VALUE)
	{
		CloseHandle(file);
	}
}

bool scenario_signature_read(wchar_t const *scenario_path, void *signature)
{
	signature_parameter_unused(scenario_path);
	signature_parameter_unused(signature);

	return true;
}

bool scenario_signature_exists(wchar_t const *scenario_path)
{
	signature_parameter_unused(scenario_path);

	return false;
}

bool scenario_signature_write(wchar_t const *scenario_path, void const *signature)
{
	signature_parameter_unused(scenario_path);
	signature_parameter_unused(signature);

	return true;
}

bool scenario_signature_is_valid(void)
{
	return true;
}

bool scenario_name_is_valid(void)
{
	return true;
}

void scenario_dump_scenario_signature_enable(void)
{
	scenario_dump_scenario_signature = true;
}

void scenario_force_signature_failure_enable(void)
{
	scenario_force_signature_failure = true;
}

void scenario_force_name_failure_enable(void)
{
	scenario_force_name_failure = true;
}

void scenario_ignore_failures_enable(void)
{
	scenario_ignore_failures = true;
}

void scenario_dump_scenario_signature_disable(void)
{
	scenario_dump_scenario_signature = false;
}

void scenario_force_signature_failure_disable(void)
{
	scenario_force_signature_failure = false;
}

void scenario_force_name_failure_disable(void)
{
	scenario_force_name_failure = false;
}

void scenario_ignore_failures_disable(void)
{
	scenario_ignore_failures = false;
}

template<typename t_type>
void signature_parameter_unused(t_type const &parameter)
{
}
