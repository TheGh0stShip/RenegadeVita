#pragma once

#include "wwbitpack_selftest.h"
#include "a21_filesystem_selftest.h"
#include "a22_w3d_selftest.h"
#include "vita_startup_report.h"

struct VitaBootstrapStatus
{
	bool user_tree_ready;
	bool retail_root_found;
	bool data_directory_found;
	bool always_dat_found;
	bool always2_dat_found;
	bool always_dbs_found;
	int directory_errors;
	int log_result;
	VitaStartup::Report report;
};

VitaBootstrapStatus Vita_Initialize_Filesystem();
int Vita_Write_A22_Startup_Log(const VitaBootstrapStatus &status,
	const WestwoodSelfTestResult &self_test,
	const A21FilesystemSelfTestResult &filesystem,
	int framebuffer_result);
int Vita_Append_A22_Result_Log(const A22W3DSelfTestResult &w3d);

const char *Vita_Pass_Fail(bool value);

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
