#ifndef RENEGADE_VITA_DEVICE_H
#define RENEGADE_VITA_DEVICE_H

// True on a PlayStation TV, which has a pad with L3/R3 but no touch surfaces.
// Owned by the controller read, which merges those two buttons on that model.
bool Renegade_Vita_Is_PSTV();

#endif
