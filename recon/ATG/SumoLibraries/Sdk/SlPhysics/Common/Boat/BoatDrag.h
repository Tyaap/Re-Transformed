#pragma once
// Hand-written. The boat's drag forces (free functions beside the water test, GetDragForceV and
// GetDragForceVSquared; defined in SlBoatWaterTest.cpp here). Linear: the speed times the two
// factors; squared: the speed squared with the speed's sign, times the two factors. The PC has no
// out-of-line copy: every call is in line across objects (/GL). Guessed: the header's name.

float GetDragForceV(float speed, float density, float coefficient);               // in line on the PC (/GL)
float GetDragForceVSquared(float speed, float density, float coefficient);        // in line on the PC (/GL)
