/* ---------- headers */

#include "cseries/cseries.h"
#include "text/draw_string.h"

/* ---------- types */

#pragma pack(push, 1)
#pragma pack(pop)

/* ---------- code */

void draw_string_initialize(void)
{
}

void draw_string_initialize_for_new_map(void)
{
	draw_string_reset_state();
}

void draw_string_dispose_from_old_map(void)
{
}

void draw_string_dispose(void)
{
}

void draw_string_reset_state(void);
