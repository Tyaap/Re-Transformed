// Hand-written. One weapon shown on the jumbo map (JumboMapHUD+0x120, 22 of them): where the
// weapon is and the texture of its icon (JumboMapHUD::GetWeaponTextureHash).
#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

struct JumboMapWeaponIcon
{
	SlSimdMath::SlVector4 m_position;                 // +0x00 the weapon's world position
	unsigned int m_texture;                             // +0x10 icon texture hash
	char m_unknown14[0xC];
};
