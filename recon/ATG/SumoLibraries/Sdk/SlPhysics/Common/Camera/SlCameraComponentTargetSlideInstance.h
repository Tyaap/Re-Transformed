#pragma once

class SlCameraComponentCommon;
class SlCameraComponentTargetSlideDef;
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentTargetSlideInstance
{
public:
	void Update(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& target, const SlCameraComponentTargetSlideDef& def);  // 0x004D9F10

	float m_offset[4]; // +0x0
};
