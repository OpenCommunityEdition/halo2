/* ---------- headers */

#include "cseries/cseries.h"
#include "dialogs/edit_text.h"

/* ---------- prototypes */

void edit_text_fix_selection(edit_text *edit);

/* ---------- private code */

void edit_text_fix_selection(edit_text *edit) // static, but nothing calls it yet
{
	short length = (short)strlen(edit->buffer);

	edit->insertion_point_index = PIN(edit->insertion_point_index, 0, length);
	edit->selection_start_index = PIN(edit->selection_start_index, NONE, length);

	if (edit->insertion_point_index == edit->selection_start_index)
	{
		edit->selection_start_index = NONE;
	}
}
