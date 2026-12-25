#ifndef __PARTICLE_SYSTEMS_H__
#define __PARTICLE_SYSTEMS_H__
#pragma once

/* ---------- types */

union real_argb_color;
union real_point3d;
union real_vector3d;

/* ---------- prototypes/PARTICLE_SYSTEMS.CPP */

void particle_systems_initialize(void);
void particle_systems_dispose(void);
void particle_systems_initialize_for_new_map(void);
void particle_systems_dispose_from_old_map(void);
void particle_systems_initialize_for_new_structure_bsp(void);
void particle_systems_dispose_from_old_structure_bsp(void);
long particle_system_new_unattached(long definition_index, real_point3d const *position, real_vector3d const *velocity, real_argb_color const *color, real scale);
long particle_system_new_attached(long definition_index, long object_index, short attachment_index);
void particle_system_orphan(long system_index);
void particle_systems_update(real dtime);
void particle_systems_render(void);

#endif // __PARTICLE_SYSTEMS_H__
