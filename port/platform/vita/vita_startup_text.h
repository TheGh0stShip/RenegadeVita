#pragma once

#include "vita_startup_report.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// What the player reads when the game cannot start: what is wrong, what to do
// about it, and one line for a bug report. The log holds every detail.
namespace VitaStartup {

struct Page {
	char text[1536] = {};
	unsigned length = 0U;

	__attribute__((format(printf, 2, 3))) void Add(const char *format, ...)
	{
		va_list list;
		va_start(list, format);
		const int count = vsnprintf(text + length, sizeof(text) - length, format, list);
		va_end(list);
		if (count > 0) length += static_cast<unsigned>(count);
		if (length >= sizeof(text)) length = sizeof(text) - 1U;
	}
};

inline void Write_Check_Failure(Page &page, const Report &report, const char *failure,
	int log_result, const char *log)
{
	const Entry *const paths = report.paths;
	int code = 0;
	page.Add("The game cannot start.\n\n");
	if (report.directory_failure) {
		code = report.directory_result;
		page.Add("This folder could not be made:\n  %s\n\nCheck that there is free space.\n",
			report.directory_failure);
	} else if (log_result < 0) {
		code = log_result;
		page.Add("This file could not be written:\n  %s\n\nCheck that there is free space.\n", log);
	} else if (!paths[Retail].directory || !paths[Data].directory) {
		code = paths[paths[Retail].directory ? Data : Retail].result;
		page.Add("The game files are missing. This folder was not found:\n  %s\n\n"
			"Copy the folder Data of Renegade on your PC to this place.\n", paths[Data].path);
	} else if (paths[Nested].directory) {
		page.Add("The folder Data is inside another folder Data. Move everything from\n  %s\nto\n  %s\n",
			paths[Nested].path, paths[Data].path);
	} else {
		page.Add("These game files are missing or cannot be read:\n");
		for (unsigned i = Always; i <= Database; ++i) {
			if (paths[i].regular) continue;
			if (code == 0) code = paths[i].result;
			page.Add("  %s\n", paths[i].path);
		}
		page.Add("\nCopy them from the folder Data of Renegade on your PC.\n");
	}
	page.Add("\nError: %s %08X\nLog: %s\n", failure, static_cast<unsigned>(code), log);
}

// The stages are those of the log.
inline void Write_Start_Stopped(Page &page, const char *stage, const char *detail,
	const char *data, const char *log)
{
	const auto is = [stage](const char *name) { return strcmp(stage, name) == 0; };
	page.Add("The game cannot start.\n\n");
	if (is("audio") || is("frame-history")) {
		page.Add(is("audio") ? "The sound could not be started.\n\n" : "There is not enough free memory.\n\n");
		page.Add("Close the game and start it again. If this happens again, restart the console.\n");
	} else if (is("cache-index")) {
		page.Add("This file could not be written:\n  %.76s\n\nCheck that there is free space.\n", detail);
	} else if (is("archive-index") || is("archive-mount")) {
		page.Add("This game file is missing or damaged:\n  %.76s\n\n"
			"Copy it again from the folder Data of Renegade on your PC to\n  %s\n", detail, data);
	} else {
		page.Add("A part of the game files could not be read:\n  %.76s\n\n"
			"Copy the folder Data of Renegade on your PC again to\n  %s\n", detail, data);
	}
	page.Add("\nError: %s\nLog: %s\n", stage, log);
}

} // namespace VitaStartup

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
