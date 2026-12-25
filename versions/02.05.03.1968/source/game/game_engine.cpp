/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_engine.h"
#include "math/color_math.h"

/* ---------- prototypes */

real linear_to_non_linear_alpha(real alpha);
void get_postgame_hilite_colors(real_argb_color *normal, real_argb_color *column_hilite, real_argb_color *winner);
static void get_selected_color(real_argb_color *selected_color);

/* ---------- code */

void game_engine_dispose(void)
{
}

real linear_to_non_linear_alpha(real alpha)
{
	real non_linear_alpha = pow(alpha, 1.9f);
	return non_linear_alpha;
}

void get_postgame_hilite_colors(real_argb_color *normal, real_argb_color *column_hilite, real_argb_color *winner)
{
	normal->red = 0.45882353f;
	normal->green = 0.72941178f;
	normal->blue = 1.0f;
	normal->alpha = 1.0f;

	column_hilite->red = 1.0f;
	column_hilite->green = 1.0f;
	column_hilite->blue = 0.0f;
	column_hilite->alpha = 1.0f;

	get_selected_color(winner);
}

static void get_selected_color(real_argb_color *selected_color)
{
	selected_color->red = 0.98000002f;
	selected_color->green = 0.95999998f;
	selected_color->blue = 0.95999998f;
	selected_color->alpha = 1.0f;
}
