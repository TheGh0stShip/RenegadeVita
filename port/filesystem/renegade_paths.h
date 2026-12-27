#pragma once

#include <stddef.h>

enum RenegadePathAccess
{
	RENEGADE_PATH_READ,
	RENEGADE_PATH_WRITE
};

struct RenegadePathRoots
{
	const char *retail;
	const char *user;
	const char *cache;
	const char *mods;
};

struct RenegadeResolvedPath
{
	bool success;
	bool existing_case_matched;
	bool writable_namespace;
	// True only after a successful directory scan proves a component absent,
	// or the directory itself reports ENOENT/ENOTDIR. Other I/O errors are not
	// negative-cache evidence.
	bool confirmed_missing;
	char physical[1024];
	char normalized_logical[768];
	char error[128];
};

// Translate a logical Renegade path at the platform boundary. Read-only game
// data defaults to retail; writes default to user. Explicit user/, cache/, and
// mods/ namespaces select their corresponding writable roots. Traversal,
// absolute host paths, and drive/device paths are rejected.
RenegadeResolvedPath Renegade_Resolve_Path(const RenegadePathRoots &roots,
	const char *logical_path, RenegadePathAccess access);

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
