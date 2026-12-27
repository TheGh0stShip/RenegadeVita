#pragma once

/*
** RVQS1 quiet storage during play.
**
** The runtime log appends and syncs once a second, and the flight recorder
** rewrites four sidecar files every 120 frames and on each mission progress
** change. All of it lands on the device that also holds the retail archives.
** Flash media can stay busy for hundreds of milliseconds after a small write
** while it reorganises blocks, and a read issued in that time waits for it,
** whichever thread wrote. Whether that explains the measured read stalls is
** the open question, so in a development build the hold is off unless the flag
** file asks for it. A package for players holds unless the file refuses it: its
** log is only read after a fault, and the game's reads come first.
**
** With the hold on, ordinary log lines stay in memory for up to
** Renegade_Quiet_Storage_Hold_Ms while gameplay frames keep arriving. Memory
** pressure, an important line (FATAL, crash, [LIFECYCLE], Teardown, Overall:),
** an explicit flush and orderly exit write at once. The log also resumes its
** usual cadence about two to three seconds after the game thread stalls or a
** loading screen starts. The recorder has no such escape: only the game thread
** requests its writes, so after a hang its sidecars can be as old as the hold.
** Saves are never delayed. Standby and leaving to the home screen ask for a
** write at once, because closing the title there ends it without an exit. That
** needs a notice of the system before it stops the title; the line 'A3.6 power:
** resume frame clock' shows the notices that came. Without one, and when the
** process is killed during play, the held lines are lost.
**
** ux0:data/renegade/user/config/quiet-storage-v1.flag containing exactly
** "RVQS1 1\n" turns the hold on and "RVQS1 0\n" off. A missing or malformed
** file keeps the default of the build.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define RENEGADE_QUIET_STORAGE_FLAG_PATH "ux0:data/renegade/user/config/quiet-storage-v1.flag"

enum : uint32_t { Renegade_Quiet_Storage_Hold_Ms = 30000U };

inline bool Renegade_Quiet_Storage_Parse_Flag(const char *value, size_t size)
{
	return value != NULL && size == 8U && memcmp(value, "RVQS1 1\n", 8U) == 0;
}

inline bool Renegade_Quiet_Storage_Read_Flag_File(const char *path, bool build_default = false)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL) return build_default;
	char value[9] = {};
	const size_t size = fread(value, 1U, sizeof(value), file);
	const bool read_ok = ferror(file) == 0;
	fclose(file);
	if (read_ok && size == 8U && memcmp(value, "RVQS1 0\n", 8U) == 0) return false;
	return (read_ok && Renegade_Quiet_Storage_Parse_Flag(value, size)) || build_default;
}
