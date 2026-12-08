#pragma once
// The boat's drag forces (free functions beside the water test, GetDragForceV and
// GetDragForceVSquared; defined in SlBoatWaterTest.cpp). Linear: the speed times the two
// factors; squared: the speed squared with the speed's sign, times the two factors. Guessed: the header's name.

float GetDragForceV(float speed, float density, float coefficient);
float GetDragForceVSquared(float speed, float density, float coefficient);
