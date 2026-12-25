/* ---------- headers */

#include "cseries/cseries.h"
#include "items/projectile_definitions.h"
#include "tag_files/tag_group_tags.h"

/* ---------- globals */

projectile_material_response_definition default_projectile_material_response =
{
	0,
	_projectile_response_disappear,
	{ EFFECT_DEFINITION_TAG, "", 0, NONE },
	{ 0, 0, 0, 0 },
	_projectile_response_disappear,
	0,
	0.0f,
	0.0f,
	0.0f,
	0.0f,
	0.0f,
	{ EFFECT_DEFINITION_TAG, "", 0, NONE },
	{ 0, 0, 0, 0 },
	_projectile_material_response_scale_effects_by_damage,
	0,
	0.0f,
	0.0f,
	{ EFFECT_DEFINITION_TAG, "", 0, NONE },
	{ 0, 0, 0, 0, 0, 0 },
	0.0f,
	0.0f,
	0.0f,
	0.0f
};
