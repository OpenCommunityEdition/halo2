#ifndef __PROGRESS_H__
#define __PROGRESS_H__
#pragma once

/* ---------- prototypes */

void progress_new(char const *description);
void progress_done(void);
long progress_update(long count, long maximum);
long progress_update_with_description(long count, long maximum, char const *description);

#endif // __PROGRESS_H__
