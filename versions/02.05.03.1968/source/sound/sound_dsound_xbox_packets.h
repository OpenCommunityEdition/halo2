#ifndef __SOUND_DSOUND_XBOX_PACKETS_H__
#define __SOUND_DSOUND_XBOX_PACKETS_H__
#pragma once

/* ---------- types */

/* ---------- prototypes/SOUND_DSOUND_XBOX_PACKETS.CPP */

unsigned long salt_from_packet_id(unsigned long);
unsigned long offset_from_packet_id(unsigned long);
unsigned long packet_id_from_salt_and_offset(unsigned char, unsigned long);
unsigned char increment_packet_salt(unsigned char, unsigned long);

#endif // __SOUND_DSOUND_XBOX_PACKETS_H__
