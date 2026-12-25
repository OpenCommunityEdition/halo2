#ifndef __ERROR_DIALOG_CHANNEL_H__
#define __ERROR_DIALOG_CHANNEL_H__
#pragma once

/* ---------- headers */

#include "interface/user_interface_channel.h"

/* ---------- classes */

class c_error_dialog_channel : public c_user_interface_channel
{
public:
	c_error_dialog_channel();
	virtual void initialize();
	virtual void initialize_for_new_map();
	virtual void dispose_from_old_map();

private:
	byte unknown34[0x20];
};

#endif // __ERROR_DIALOG_CHANNEL_H__
