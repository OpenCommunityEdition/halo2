/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_dialogue.h"
#include "editor/vocalization_string_editor.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"

#ifdef TAG_BUILD

/* ---------- globals */

c_vocalization_string_editor g_vocalization_string_editor;

/* ---------- code */

void c_vocalization_string_editor::initialize(long tag_index)
{
	ai_dialogue_definitions *dialogue_globals;

	clear();
	dialogue_globals = (ai_dialogue_definitions *)tag_get(AI_DIALOGUE_DEFINITION_TAG, tag_index);
	add_vocalizations(add_root(dialogue_globals->vocalizations.count), &dialogue_globals->vocalizations);
	sort();
}

void c_vocalization_string_editor::dispose(void)
{
	clear();
}

void c_vocalization_string_editor::add_vocalizations(long parent_index, tag_block const *vocalizations)
{
	for (long i = 0; i < vocalizations->count; i++)
	{
		vocalization *vocalization = TAG_BLOCK_GET_ELEMENT(vocalizations, i, struct vocalization);
		tag_block const *children = &vocalization->vocalization_children;

		add_vocalizations(
			add_child(parent_index, i, children->count, string_id_get_string_const(vocalization->vocalization_name), children->count > 0),
			children);
	}
}

#endif // TAG_BUILD
