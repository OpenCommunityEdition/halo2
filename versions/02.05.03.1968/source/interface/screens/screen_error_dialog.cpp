/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/screens/screen_error_dialog.h"
#include "interface/user_interface_controller.h"

/* ---------- public code */

bool c_screen_error_dialog::handle_event(s_event_record *event)
{
	bool handled = false;

	if (event->type == _event_type_button_press)
	{
		switch (event->component)
		{
		case _controller_component_button_b:
		case _controller_component_button_back:
			handled = true;
			break;
		case _controller_component_button_y:
			handled = true;
			break;
		}
	}

	return handled;
}
