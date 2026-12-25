/* ---------- headers */

#include "cseries/cseries.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "math/real_math.h"

/* ---------- prototypes */

void weapon_trigger_idle(long weapon_index, short trigger_index);
void weapon_trigger_change_state(long weapon_index, short trigger_index, short new_state, short new_state_timer); // static, not matched yet
void projectile_distribute(real_vector3d *forward, real_vector3d *up, short distribution_function, real distribution_angle, short index, short count);
bool weapon_state_interruptable(long old_state, long new_state);

/* ---------- code */

void projectile_distribute(real_vector3d *forward, real_vector3d *up, short distribution_function, real distribution_angle, short index, short count) // static, but nothing calls it yet
{
	real phase;
	real sine_phase;
	real cosine_phase;

	if (TEST_BIT(count, 0))
	{
		if (index == 0)
		{
			phase = 0.0f;
		}
		else
		{
			short integer_phase = index - 1;

			integer_phase = TEST_BIT(integer_phase, 0) ? integer_phase >> 1 : -(integer_phase >> 1);
			phase = integer_phase;
		}
	}
	else
	{
		phase = (index >> 1) - 0.5f;

		if (TEST_BIT(index, 0))
		{
			phase = -phase;
		}
	}

	phase *= distribution_angle;
	cosine_phase = cosine(phase);
	sine_phase = sine(phase);

	switch (distribution_function)
	{
	case _weapon_barrel_distribution_horizontal_fan:
		rotate_vector_about_axis(forward, up, sine_phase, cosine_phase);
		break;
	}
}

void weapon_trigger_idle(long weapon_index, short trigger_index) // static, but nothing calls it yet
{
	weapon_trigger_change_state(weapon_index, trigger_index, _trigger_state_idle, 0);
}

bool weapon_state_interruptable(long old_state, long new_state) // static, but nothing calls it yet
{
	bool interruptable = false;

	switch (old_state)
	{
	case _weapon_state_idle:
		interruptable = true;
		break;
	case _weapon_state_primary_recoil:
	case _weapon_state_secondary_recoil:
		interruptable = new_state >= old_state;
		break;
	}

	return interruptable;
}
