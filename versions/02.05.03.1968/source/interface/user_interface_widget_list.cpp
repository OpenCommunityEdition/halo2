/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface_widget.h"
#include "interface/user_interface_widget_list.h"

/* ---------- public code */

void c_list_widget::remove_all_items(void)
{
	while (get_children() != NULL)
	{
		remove_item(get_children());
	}
}

c_user_interface_widget *c_list_widget::get_list_item_widget_from_item_data_index(long data_index)
{
	c_user_interface_widget *child;
	for (child = get_children(); child != NULL; child = child->get_next())
	{
		if (get_list_item_data_index(child) == data_index)
		{
			break;
		}
	}
	return child;
}
