#pragma once
// Hand-written: what a global illumination volume stores per grid cell, and the result of looking
// a position up in its grid (SeGiInstanceVolume::InterpolationIndexResult). Known from SeGIManager and
// SeGiInstanceVolume. Guessed: all names, and that the three vectors are lighting.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SeGiLightingCell
{
public:
	SlSimdMath::SlVector4 m_rows[3];
};
