/* ---------- headers */

#include "stdafx.h"
#include "guerilla/guerilla_application.h"
#include "guerilla/idle_handler.h"

/* ---------- code */

bool guerilla_application::should_save_silently()
{
	return m_save_silently;
}
