#ifndef __MAIN_H__
#define __MAIN_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

enum e_main_pregame_frame;

/* ---------- prototypes */

void main_loop(void);
void main_exit_game(void);
void main_revert_map(void);
void main_skip_cinematic(void);
void main_save_map(void);
void main_save_core(void);
void main_load_core(void);
void main_load_core_name(char const *core_name);
void main_switch_structure_bsp(short new_structure_bsp_index);
void main_run_demos(void);
bool main_time_halted(void);
void main_events_reset(void);
void main_halt_and_display_errors(void);
bool main_halted_with_errors(void);
void main_crash(char const *str);
void main_print_version(void);
void main_prepare_for_xlaunch_new_image(void);
bool main_startup_sequence(void);
void main_halt_and_catch_fire(void);
void main_save_core_name(char const *core_name);
void main_menu_launch(void);
void main_reset_map(void);

/* ---------- globals */

extern bool debug_console_pauses_game;
extern bool debug_no_drawing;
extern bool check_system_heap;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void telnet_console_process(void);
void main_loop_pregame_render(void);
void main_skip_time(long);
void main_won_map(void);
void main_lost_map(void);
void main_roll_credits(void);
void main_start_time(void);
void main_stop_time(void);

#endif // __MAIN_H__
