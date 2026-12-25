/* ---------- headers */

#include "cseries/cseries.h"
#include "cutscene/cinematics.h"

/* ---------- code */

void cinematic_dispose(void)
{
}

void cinematic_set_title(short index)
{
	cinematic_set_title_delayed(index, 0.0f);
}

void cinematic_set_title_delayed(short index, real delay);
