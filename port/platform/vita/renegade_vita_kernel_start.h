#pragma once

// Reads config/kernels-v1.flag, runs every arithmetic kernel against its
// scalar original on fixed inputs and enables the kernels that were asked for
// and gave the same bits. Call once, before the renderer starts.
void Renegade_Kernels_Start();
