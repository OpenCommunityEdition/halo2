#ifndef __PARTICLES_H__
#define __PARTICLES_H__
#pragma once

/* ---------- types */

struct new_old_particle_data;

/* ---------- prototypes/PARTICLES.CPP */

void particles_initialize(void);
void particles_dispose(void);
void particles_initialize_for_new_map(void);
void particles_dispose_from_old_map(void);
void particles_initialize_for_new_structure_bsp(void);
void particles_dispose_from_old_structure_bsp(void);
void particle_new(new_old_particle_data const *data);
void particle_delete(long particle_index);
void particles_update(real dt);
void particles_stop_on_first_person_weapon(long local_player_index);
real particle_get_radius(long particle_index);

#endif // __PARTICLES_H__
