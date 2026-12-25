/* ---------- headers */

#include <xtl.h>
#include "cseries/cseries.h"
#include "sound/sound_dsound_xbox_source.h"

/* ---------- public code */

void c_platform_source_datum::dispose()
{
	if (m_stream)
	{
		m_stream->Release();
		m_stream = NULL;
	}
}
