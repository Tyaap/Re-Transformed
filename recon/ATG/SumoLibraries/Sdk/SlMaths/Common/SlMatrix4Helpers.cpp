// Builds a transform that looks along a direction: row 2 is the normalised direction, row 0 the
// normalised cross product of the up vector with it, row 1 the normalised cross product of row 2
// with row 0 and row 3 the position with w forced to 1. Used by the weapon and replay cameras
// and by the blast and mine weapons.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

void SlMatrix4_FromDirection(SlSimdMath::SlMatrix4* out, const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& up,
	const SlSimdMath::SlVector4& position)
{
	using namespace SlSimdMath;
	// each row stored, then read back to be normalised in place
	out->row[2] = direction;
	Normalise3(SlVec(out->row[2])).Store(out->row[2]);
	Cross3(SlVec(up), SlVec(out->row[2])).Store(out->row[0]);
	Normalise3(SlVec(out->row[0])).Store(out->row[0]);
	Cross3(SlVec(out->row[2]), SlVec(out->row[0])).Store(out->row[1]);
	Normalise3(SlVec(out->row[1])).Store(out->row[1]);
	SetW(SlVec(position), SlVec(cOne)).Store(out->row[3]);
}
