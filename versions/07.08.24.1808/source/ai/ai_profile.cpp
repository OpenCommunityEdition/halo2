/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_profile.h"

/* ---------- globals */

ai_profile_state ai_profile;

/* ---------- code */

/* the only function of 2004's file that the tools of 2007 have */
void ai_profile_initialize(void)
{
	csmemset(&ai_profile, 0, sizeof(ai_profile));
	ai_profile.show = true;
}
