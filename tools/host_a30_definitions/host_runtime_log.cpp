#include "a30_vita_runtime.h"

#include <stdarg.h>
#include <stdio.h>

// Preserve campaign diagnostics on the host without linking Vita storage APIs.
int A30_Vita_Log(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	const int written = vfprintf(stderr, format, args);
	va_end(args);
	return written > 0 && fputc('\n', stderr) != EOF ? 0 : -1;
}
