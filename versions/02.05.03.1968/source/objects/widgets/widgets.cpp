/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"
#include "objects/widgets/widget_types.h"
#include "objects/widgets/widgets.h"

/* ---------- macros */

#define widget_get(index) (DATUM_GET(widget_data, index, widget_datum))

/* ---------- types */

struct widget_datum
{
	short identifier;
	short type;
	long type_datum_index;
	long next_widget_index;
};

/* ---------- globals */

s_data_array *widget_data;

/* ---------- public code */

bool widgets_need_lighting(long widget_index)
{
	bool result = false;

	while (widget_index != NONE)
	{
		widget_datum *widget = widget_get(widget_index);
		widget_type_definition *type_definition = widget_type_definition_get(widget->type);

		if (type_definition->needs_lighting)
		{
			result = true;
			break;
		}

		widget_index = widget->next_widget_index;
	}

	return result;
}
