#pragma once
#include "SlCameraBoostClass.h"

class SlCameraComponentBoostDef;
class SlCameraComponentCommon;
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentBoostInstance
{
public:
	void UpdateBoost(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4&, float& fov,
		const SlCameraComponentBoostDef& def);  // 0x004C95A0

	SlCameraBoost m_boosts[10]; // +0x0
	unsigned int m_newest; // +0xC8
};
