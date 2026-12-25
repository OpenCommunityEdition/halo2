#ifndef __AI_COMMUNICATION_H__
#define __AI_COMMUNICATION_H__
#pragma once

/* ---------- constants */

enum
{
	_ai_communication_death = 0,
	_ai_communication_killing_spree,
	_ai_communication_hurt,
	_ai_communication_damage,
	_ai_communication_sighted_enemy,
	_ai_communication_found_enemy,
	_ai_communication_unexpected_enemy,
	_ai_communication_found_dead_friend,
	_ai_communication_allegiance_changed,
	_ai_communication_grenade_throwing,
	_ai_communication_grenade_startle,
	_ai_communication_grenade_sighted,
	_ai_communication_grenade_danger,
	_ai_communication_lost_contact,
	_ai_communication_blocked,
	_ai_communication_alert_noncombat,
	_ai_communication_search_start,
	_ai_communication_search_query,
	_ai_communication_search_report,
	_ai_communication_search_abandon,
	_ai_communication_search_group_abandon,
	_ai_communication_uncover_start,
	_ai_communication_advance,
	_ai_communication_retreat,
	_ai_communication_cover,
	_ai_communication_sighted_friend_player,
	_ai_communication_shooting,
	_ai_communication_shooting_vehicle,
	_ai_communication_shooting_berserk,
	_ai_communication_shooting_group,
	_ai_communication_shooting_traitor,
	_ai_communication_flee,
	_ai_communication_flee_leader_died,
	_ai_communication_flee_idle,
	_ai_communication_attempted_flee,
	_ai_communication_hiding_finished,
	_ai_communication_vehicle_entry,
	_ai_communication_vehicle_exit,
	_ai_communication_vehicle_woohoo,
	_ai_communication_vehicle_scared,
	_ai_communication_vehicle_falling,
	_ai_communication_surprise,
	_ai_communication_berserk,
	_ai_communication_melee,
	_ai_communication_dive,
	_ai_communication_uncover_exclamation,
	_ai_communication_falling_to_death,
	_ai_communication_leap,
	_ai_communication_postcombat_alone,
	_ai_communication_postcombat_unscathed,
	_ai_communication_postcombat_wounded,
	_ai_communication_postcombat_massacre,
	_ai_communication_postcombat_triumph,
	_ai_communication_postcombat_check_enemy,
	_ai_communication_postcombat_check_friend,
	_ai_communication_postcombat_shoot_corpse,
	_ai_communication_postcombat_celebrate,
	NUMBER_OF_AI_COMMUNICATION_TYPES
};

/* ---------- types */

struct ai_information_data;
struct ai_information_packet;

/* ---------- prototypes/AI_COMMUNICATION.CPP */

void ai_communication_initialize(void);
void ai_communication_dispose(void);
void ai_communication_initialize_for_new_map(void);
void ai_communication_dispose_from_old_map(void);
char const *ai_communication_get_type_name(short communication_type);
short ai_communication_get_type_by_name(char const *name);
void ai_communication_packet_new(ai_information_packet *information);
void ai_communication_event(short, long, long, short, short, ai_information_data *);
void ai_communication_started(long unit_index, short priority, short vocalization_type, ai_information_packet *ai_information);
void ai_communication_notify(long unit_index, short priority, short vocalization_type, ai_information_packet *ai_information);
void ai_communication_finished(long unit_index, short priority, short vocalization_type, bool reply_to_player, long preselected_reply_actor_index, ai_information_packet *ai_information);
void actor_communication_update(long actor_index);
short actor_communication_team(long actor_index);
real ai_communication_get_player_rating(long unit_index, bool test_line_of_sight, long *unit_index_reference, real *distance_reference);
bool ai_conversation(short conversation_definition_index, bool scripted);
short ai_conversation_status(short conversation_definition_index);
short ai_conversation_line(short conversation_definition_index);
void ai_conversation_stop(short conversation_definition_index);
void ai_conversation_advance(short conversation_definition_index);
void ai_conversation_update(void);
void ai_conversation_actor_deleted(long actor_index);
void ai_conversation_unit_died(long unit_index, bool deleted);
void ai_conversation_finish(long conversation_index, bool unable_to_begin, bool success);

#endif // __AI_COMMUNICATION_H__
