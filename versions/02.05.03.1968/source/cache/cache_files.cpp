/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include <xtl.h>

/* ---------- code */

void tag_iterator_new(tag_iterator *iterator, unsigned long key_group_tag)
{
	iterator->iterator.absolute_index = 0;
	iterator->key_group_tag = key_group_tag;
}
