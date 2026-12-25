/* ---------- headers */

#include "cseries/cseries.h"
#include "saved_games/player_profile.h"

/* ---------- code */

real_argb_color player_profile_get_argb_color(long index)
{
	real_rgb_color _rgb_color = player_profile_get_rgb_color(index);
	real_argb_color _argb_color;

	_argb_color.alpha = 1.0f;
	_argb_color.rgb = _rgb_color;

	return _argb_color;
}

real_rgb_color player_profile_get_rgb_color(long index);
