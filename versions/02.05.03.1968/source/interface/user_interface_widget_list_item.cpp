/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface_widget_list_item.h"

/* ---------- public code */

bool c_list_item_widget::contains_valid_data()
{
	return get_data_index() != NONE;
}
