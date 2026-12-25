#ifndef __HS_SCENARIO_DEFINITIONS_H__
#define __HS_SCENARIO_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	k_maximum_hs_scripts_per_scenario = 1024,
	k_maximum_hs_syntax_nodes_per_scenario = 0x7C00,
	k_maximum_hs_syntax_nodes_free_space = 512
};

/* ---------- types */

struct hs_script
{
	char name[32];
	short script_type;
	short return_type;
	long root_expression_index;
	long unused[13];
};

struct hs_tag_reference
{
	long runtime_instance_index;
	long runtime_timestamp;
	long unused[4];
	tag_reference reference;
};

struct hs_source_file
{
	char name[32];
	tag_data source;
};

#endif // __HS_SCENARIO_DEFINITIONS_H__
