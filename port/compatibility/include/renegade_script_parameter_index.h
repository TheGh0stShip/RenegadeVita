#pragma once
#include <ctype.h>
#include <string.h>
#include <strings.h>

// The map interface names a field before its default or type. Treat a
// comma as the end of a field, even after a default. Stop at the same
// byte as the provider's copy would, including a truncated final name.
inline int Renegade_Parameter_Index(const char *description, const char *name,
	size_t limit = 511U)
{
	if (!description || !name) return -1;
	const size_t length = strlen(name);
	if (length > limit) return -1;
	if (length && (isspace(static_cast<unsigned char>(name[0])) ||
		isspace(static_cast<unsigned char>(name[length-1])) || strpbrk(name,",=:\n"))) return -1;
	const size_t bytes = strnlen(description, limit);
	const char *end = description + bytes;
	int index = 0;
	for (const char *p = description; p < end; ++index) {
		while (p != end && *p != '\n' && isspace(static_cast<unsigned char>(*p))) ++p;
		if (static_cast<size_t>(end-p) >= length && !strncasecmp(p,name,length)) {
			const char *tail = p + length;
			while (tail != end && *tail != '\n' && isspace(static_cast<unsigned char>(*tail))) ++tail;
			if (tail == end || *tail == ',' || *tail == ':' || *tail == '=' || *tail == '\n') return index;
		}
		const void *comma = memchr(p,',',end-p);
		if (!comma) break;
		p = static_cast<const char *>(comma) + 1;
	}
	return -1;
}
