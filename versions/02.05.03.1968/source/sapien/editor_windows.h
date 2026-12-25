#ifndef __EDITOR_WINDOWS_H__
#define __EDITOR_WINDOWS_H__
#pragma once
bool editor_process_keys(bool process);
bool editor_is_key_down(int key);
void editor_set_game_focus(void);
void editor_release_game_focus(void);
#endif
