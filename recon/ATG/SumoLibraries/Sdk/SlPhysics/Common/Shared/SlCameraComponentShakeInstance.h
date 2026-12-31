#pragma once
#include "SlCameraComponentAccel.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"

class SlCameraComponentCommon;
class SlCameraComponentGenShakeDef;
class SlCameraComponentShakeDef;
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentShakeInstance
{
public:
	void UpdateSpeedShake(const SlCameraComponentCommon& common, SlSimdMath::SlMatrix4& matrix, const SlCameraComponentShakeDef& def);  // 0x004C9CA0
	void UpdateGenericShake(const SlCameraComponentCommon& common, SlSimdMath::SlMatrix4& matrix, const SlCameraComponentGenShakeDef& def, float weight);  // 0x004CA360
	void UpdateCollisionBump(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& position, const SlCameraComponentShakeDef& def);  // 0x004CA910
	void UpdateCollisionLean(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& position, const SlCameraComponentShakeDef& def);  // 0x004CAB70

	SlCameraShakePerlinNoiseInstance m_speedNoise; // +0x0
	SlCameraShakePerlinNoiseInstance m_genericNoise; // +0x14
	SlCameraSpring m_bumpSprings[3]; // +0x28
	float m_bumpTimer; // +0x70
	float m_lean; // +0x74
	float m_leanSide; // +0x78
	float m_leanTimer; // +0x7C
};
