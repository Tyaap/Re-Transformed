#pragma once
#include "SlMaths/Common/SlVector4.h"

class SlCameraComponentCommon;
class SlCameraComponentEulerDef;
class SlCameraSubject;
namespace SlSimdMath { class SlQuaternion; }
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentEulerInstance
{
public:
	static void GetQuaternionfromEulers(SlSimdMath::SlQuaternion& result, float a, float b, float c);  // 0x004C71B0
	static void GetEulersFromQuaternion(const SlSimdMath::SlQuaternion& quaternion, float& heading, float& attitude, float& bank);  // 0x004C7360
	void Update(float dt, const SlCameraSubject* subject, unsigned int reset, const SlCameraComponentEulerDef& def, const SlSimdMath::SlVector4& upVector);  // 0x004C74E0
	void UpdateFreeLook(const SlCameraComponentCommon& common, SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& pivot, SlSimdMath::SlVector4& target,
		SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& axis);  // 0x004C9240

	char m_unknown0[0x40];
	float m_rawHeading; // +0x40
	float m_rawBank; // +0x44
	float m_rawAttitude; // +0x48
	float m_angle; // +0x4C
	float m_heading; // +0x50
	float m_bank; // +0x54
	float m_attitude; // +0x58
	float m_lean; // +0x5C
	float m_speed; // +0x60
	SlSimdMath::SlVector4 m_target; // +0x70
	SlSimdMath::SlVector4 m_previousRotation; // +0x80
};
