#ifndef __GAME_STATISTICS_H__
#define __GAME_STATISTICS_H__
#pragma once

/* ---------- types */

/* ---------- prototypes/GAME_STATISTICS.CPP */

void game_statistics_start(void);
void game_statistics_stop(short winning_team_index);
void game_statistics_record_damage(long object_index, real damage, long owner_player_index, long owner_object_index, short owner_team_index);
void game_statistics_record_kill(long object_index, long owner_player_index, long owner_object_index, short owner_team_index);

#endif // __GAME_STATISTICS_H__
