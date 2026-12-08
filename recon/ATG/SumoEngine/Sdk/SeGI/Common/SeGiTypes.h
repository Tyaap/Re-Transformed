#pragma once
// What a global illumination volume stores per grid cell. Guessed: all names, and that the three
// vectors are lighting.
#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SeGiLightingCell
{
public:
	SlSimdMath::SlVector4 m_rows[3];
};
