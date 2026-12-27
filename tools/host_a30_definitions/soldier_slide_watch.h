#pragma once

// Diagnostic of the host engine: reports a soldier who moves over the ground while
// his animation shows him standing. It only reads the game.

// Once per simulated frame, after the objects have done their work. With
// everybody unset only soldiers other than the player are watched.
void Soldier_Slide_Watch_Frame(bool everybody = false);
// Before a level is unloaded: ends the open reports and writes the totals.
void Soldier_Slide_Watch_End();
// Logs every change of state of one soldier; -1 for all who hang on a film's bone.
void Soldier_Slide_Watch_Trace(int id);

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
