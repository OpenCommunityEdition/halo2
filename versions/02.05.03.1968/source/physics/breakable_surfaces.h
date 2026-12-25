#ifndef __BREAKABLE_SURFACES_H__
#define __BREAKABLE_SURFACES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	k_maximum_breakable_surfaces_per_structure_bsp = 256,
	k_maximum_breakable_surfaces_per_instanced_geometry_instance = 8
};

/* ---------- forward declarations */

struct damage_data;

/* ---------- types */

struct damage_data;

struct s_breakable_surface_definition
{
	real maximum_vitality;
	tag_reference effect;
	tag_reference sound;
	/* c_particle_system_definition */
	tag_block particle_effects;
	real particle_density;
};

/* ---------- prototypes */

bool breakable_surface_extant(short breakable_surface_index);
void breakable_surface_damage(short breakable_surface_index, damage_data const *damage_data, long seed_surface_index);
byte const *breakable_surface_flags_get(long instanced_geometry_instance_index);
void breakable_surface_damage_area_of_effect(damage_data const *damage_data);
void breakable_surfaces_initialize(void);
void breakable_surfaces_dispose(void);
void breakable_surfaces_initialize_for_new_map(void);
void breakable_surfaces_dispose_from_old_map(void);
void breakable_surfaces_reset(void);
void breakable_surfaces_enable(bool enable);

/* ---------- globals */

extern bool breakable_surface_effect_enabled;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct breakable_surface_datum;

breakable_surface_datum *breakable_surface_get(short breakable_surface_index);
s_breakable_surface_definition *breakable_surface_get(long breakable_surface_index);

#endif // __BREAKABLE_SURFACES_H__
