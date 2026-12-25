/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"

/* ---------- prototypes */

char const *tag_block_get_name(tag_block const *block);

/* ---------- code */

void tag_load_missing_tags_reset(void)
{
}

void tag_load_missing_tags_report(void)
{
}

char const *tag_block_get_name(tag_block const *block) // static, but nothing calls it yet
{
	char const *block_name = "";

	block_name = "<unknown>";

	return block_name;
}
