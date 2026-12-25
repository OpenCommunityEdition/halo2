/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "text/text_group.h"

/* ---------- code */

char *string_list_get_string(long tag_index, short string_index)
{
	char *string = "<missing string>";

	if (tag_index != NONE)
	{
		string_list_group_header *string_list = (string_list_group_header *)tag_get(STRING_LISTS_GROUP_TAG, tag_index);

		if (string_index >= 0 && string_index < string_list->string_references.count)
		{
			string_list_string_reference *reference = TAG_BLOCK_GET_ELEMENT(&string_list->string_references, string_index, string_list_string_reference);

			if (reference->string.size > 0)
			{
				string = (char *)reference->string.address;
			}
		}
	}

	return string;
}

wchar_t *unicode_string_list_get_string(long tag_index, short string_index)
{
	wchar_t *string = L"<missing string>";

	if (tag_index != NONE)
	{
		unicode_string_list_group_header *string_list = (unicode_string_list_group_header *)tag_get(UNICODE_STRING_LISTS_GROUP_TAG, tag_index);

		if (string_index >= 0 && string_index < string_list->string_references.count)
		{
			unicode_string_list_string_reference *reference = TAG_BLOCK_GET_ELEMENT(&string_list->string_references, string_index, unicode_string_list_string_reference);

			if (reference->string.size > 0)
			{
				string = (wchar_t *)reference->string.address;
			}
		}
	}

	return string;
}
