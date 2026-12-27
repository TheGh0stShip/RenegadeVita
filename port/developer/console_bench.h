#pragma once

// Development diagnostic: small measurements on the console itself, before the
// first menu. Off unless the one-shot request
// ux0:data/renegade/user/config/dev-bench-v1.txt exists when the title starts;
// empty unless RENEGADE_VITA_DEVELOPMENT_CHECKPOINT is set.
//
// "RVBN1 all\n" runs every group, "RVBN1 clock,draw\n" the named ones
// (console_bench_policy.h). The request is removed before the first
// measurement, so a run that stops the title cannot repeat itself. A run ends
// after 20 seconds, changes no clock or setting, writes only one temporary
// file below ux0:data/renegade/user, which it removes, and puts back the
// render state. Each result is one line "A4 bench v1: ..." in the runtime log;
// tools/console_bench_table.py turns the lines into a table.
#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
void Console_Bench_Run_If_Requested();
#else
inline void Console_Bench_Run_If_Requested() {}
#endif
