// The objective markers that the mission scripts show on the HUD, under the
// names they use. The HUD loads one in the frame that adds the objective.
#pragma once

static const char *const ObjectiveMarkerNames[] = {
	"POG_M00_1_01.TGA",
	"POG_M00_1_02.TGA",
	"POG_M00_1_03.TGA",
	"POG_M00_1_04.TGA",
	"POG_M00_1_05.TGA",
	"POG_M00_1_06.TGA",
	"POG_M01_1_01.TGA",
	"POG_M01_1_02.TGA",
	"POG_M01_1_03.TGA",
	"POG_M01_1_04.TGA",
	"POG_M01_2_01.TGA",
	"POG_M01_2_02.TGA",
	"POG_M01_2_03.TGA",
	"POG_M01_2_04.TGA",
	"POG_M01_2_05.TGA",
	"POG_M01_2_06.TGA",
	"POG_M01_2_08.TGA",
	"POG_M02_1_03.TGA",
	"POG_M02_1_04.TGA",
	"POG_M02_2_01.TGA",
	"POG_M02_2_02.TGA",
	"POG_M02_2_03.TGA",
	"POG_M02_2_04.TGA",
	"POG_M02_2_05.TGA",
	"POG_M02_2_06.TGA",
	"POG_M02_2_07.TGA",
	"POG_M02_2_08.TGA",
	"POG_M02_2_09.TGA",
	"POG_M02_2_10.TGA",
	"POG_M02_2_11.TGA",
	"POG_M02_2_12.TGA",
	"POG_M02_2_13.TGA",
	"POG_M02_2_14.TGA",
	"POG_M02_2_15.TGA",
	"POG_M03_1_01.TGA",
	"POG_M03_1_02.TGA",
	"POG_M03_1_03.TGA",
	"POG_M03_1_04.TGA",
	"POG_M03_2_01.TGA",
	"POG_M03_2_02.TGA",
	"POG_M04_1_01.TGA",
	"POG_M04_1_02.TGA",
	"POG_M04_1_03.TGA",
	"POG_M04_1_04.TGA",
	"POG_M04_1_05.TGA",
	"POG_M04_1_06.TGA",
	"POG_M04_1_07.TGA",
	"POG_M04_2_01.TGA",
	"POG_M04_2_02.TGA",
	"POG_M05_1_01.TGA",
	"POG_M05_1_02.TGA",
	"POG_M05_1_03.TGA",
	"POG_M05_1_04.TGA",
	"POG_M05_1_05.TGA",
	"POG_M05_2_01.TGA",
	"POG_M05_2_03.TGA",
	"POG_M05_2_04.TGA",
	"POG_M05_2_06.TGA",
	"POG_M05_2_07.TGA",
	"POG_M06_1_01.TGA",
	"POG_M06_1_03.TGA",
	"POG_M06_1_04.TGA",
	"POG_M06_1_05.TGA",
	"POG_M07_1_01.TGA",
	"POG_M07_1_02.TGA",
	"POG_M07_1_03.TGA",
	"POG_M07_1_04.TGA",
	"POG_M07_1_05.TGA",
	"POG_M07_2_03.TGA",
	"POG_M07_2_04.TGA",
	"POG_M07_2_05.TGA",
	"POG_M07_2_06.TGA",
	"POG_M07_2_07.TGA",
	"POG_M08_1_01.TGA",
	"POG_M08_1_02.TGA",
	"POG_M08_1_03.TGA",
	"POG_M08_1_04.TGA",
	"POG_M08_2_01.TGA",
	"POG_M08_2_02.TGA",
	"POG_M08_2_03.TGA",
	"POG_M09_1_01.TGA",
	"POG_M09_1_02.TGA",
	"POG_M09_1_03.TGA",
	"POG_M10_1_01.TGA",
	"POG_M10_1_02.TGA",
	"POG_M10_1_04.TGA",
	"POG_M10_1_05.TGA",
	"POG_M10_1_07.TGA",
	"POG_M10_1_08.TGA",
	"POG_M10_2_01.TGA",
	"POG_M10_2_02.TGA",
	"POG_M10_2_03.TGA",
	"POG_M10_2_05.TGA",
	"POG_M10_2_06.TGA",
	"POG_M10_2_07.TGA",
	"POG_M10_2_11.TGA",
	"POG_M10_2_12.TGA",
	"POG_M11_1_01.TGA",
	"POG_M11_1_02.TGA",
	"POG_M11_1_03.TGA",
	"POG_M11_1_04.TGA",
};

// Markers that a mission's scripts take from another mission.
struct BorrowedObjectiveMarker { const char *mission, *name; };
static const BorrowedObjectiveMarker BorrowedObjectiveMarkers[] = {
	{ "M01", "POG_M02_2_01.TGA" }, { "M02", "POG_M07_2_05.TGA" }, { "M02", "POG_M08_1_04.TGA" },
	{ "M06", "POG_M08_2_02.TGA" }, { "M09", "POG_M08_1_03.TGA" }, { "M10", "POG_M03_1_02.TGA" },
	{ "M11", "POG_M07_1_04.TGA" },
};

// Calls load(name) for the markers of the mission and the radar star.
template <typename Load>
unsigned For_Each_Objective_Marker(const char *archive, Load load)
{
	unsigned count = 0U;
	for (const char *name : ObjectiveMarkerNames) {
		if (strnicmp(name + 4, archive, 3) != 0) continue;
		load(name);
		++count;
	}
	for (const BorrowedObjectiveMarker &marker : BorrowedObjectiveMarkers) {
		if (strnicmp(marker.mission, archive, 3) != 0) continue;
		load(marker.name);
		++count;
	}
	if (count != 0U) load("HUD_STAR.TGA");
	return count;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
