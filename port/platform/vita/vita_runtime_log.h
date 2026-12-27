#pragma once

// Appends one durable renderer breadcrumb to the shared runtime log.  The file
// handle is retained after first use, while each completed record is still
// synchronized so the last finished graphics/input stage survives a later hang.
// Cold: the compiler places the blocks that lead to a log line behind the code
// that runs each frame, instead of in the middle of it.
__attribute__((cold, noinline))
int Vita_Append_A22_Runtime_Breadcrumb(const char *subsystem,
	const char *format, ...);
