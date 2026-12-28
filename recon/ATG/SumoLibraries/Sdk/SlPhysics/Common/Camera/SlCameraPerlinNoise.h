#pragma once

class SlCameraPerlinNoise
{
public:
	SlCameraPerlinNoise() : m_fYawScale(0.0f), m_fPitchScale(0.0f), m_fRollScale(0.0f), m_fPerlinPersistence(0.16f), m_uPerlinOctaves(3), m_fSmooth(1.0f) {}
	static float GetPerlinNoise(float, float, int);  // 0x004A5000

	float m_fYawScale; // +0x0
	float m_fPitchScale; // +0x4
	float m_fRollScale; // +0x8
	float m_fPerlinPersistence; // +0xC
	unsigned int m_uPerlinOctaves; // +0x10
	float m_fSmooth; // +0x14
};

class SlCameraShakePerlinNoiseInstance
{
public:
	// not in the original: the trackside camera's shake can start without the reset that sets these
	SlCameraShakePerlinNoiseInstance() : m_previousPitch(0.0f), m_previousYaw(0.0f), m_previousRoll(0.0f), m_time(0.0f), m_direction(1.0f) {}
	// n (not in the original): the call's step in 60 Hz steps (SeTickRate::NForDt), for the smoothing; dt is scaled by the caller
	void Update(const SlCameraPerlinNoise& def, float dt, float scale, float& yaw, float& pitch, float& roll, float n = 1.0f);  // 0x004A50B0

	float m_previousPitch; // +0x0
	float m_previousYaw; // +0x4
	float m_previousRoll; // +0x8
	float m_time; // +0xC
	float m_direction; // +0x10
};
