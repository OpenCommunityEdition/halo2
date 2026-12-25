#ifndef __AI_COMMUNICATION_H__
#define __AI_COMMUNICATION_H__
#pragma once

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
