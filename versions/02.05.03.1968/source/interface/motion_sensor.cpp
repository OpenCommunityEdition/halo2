/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/motion_sensor.h"

/* ---------- constants */

enum
{
	_hud_blip_type_medium = 0,
	_hud_blip_type_small,
	_hud_blip_type_large,
	NUMBER_OF_HUD_BLIP_TYPES
};

/* ---------- prototypes */

real blip_size_get(char size_type);

/* ---------- code */

void motion_sensor_dispose(
	void)
{
}

void motion_sensor_dispose_from_old_map(
	void)
{
}

real blip_size_get( // static, but nothing calls it yet
	char size_type)
{
	static real sizes[NUMBER_OF_HUD_BLIP_TYPES] = { 0.0f, -0.75f, 1.0f };
	real size = sizes[size_type];

	return size;
}
