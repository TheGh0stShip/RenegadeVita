#pragma once

// Execution counts for a profile guided build (RENEGADE_VITA_PGO=generate).
// An ordinary build has none of this: the call below is then empty.

#if RENEGADE_COMPILER_PROFILE
// Writes the counts collected so far as one file into the given folder.
// Returns the number of compiled units in it, 0 if nothing could be written.
// The counts keep running, so a later call holds everything again.
unsigned Renegade_Write_Compiler_Profile(const char *folder, const char *name);
#else
inline unsigned Renegade_Write_Compiler_Profile(const char *, const char *) { return 0U; }
#endif
