#pragma once

class SlCameraPerlinNoise
{
public:
	static float GetPerlinNoise(float x, float persistence, int octaves);  // 0x004A5000
};

// how a camera shakes: the scale of each axis and the noise
class SlCameraShakePerlinNoiseDef
{
public:
	SlCameraShakePerlinNoiseDef() : m_fYawScale(0.0f), m_fPitchScale(0.0f), m_fRollScale(0.0f), m_fPerlinPersistence(0.16f), m_uPerlinOctaves(3), m_fSmooth(1.0f) {}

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
	// step: how far the noise's clock moves; dt (not in the original): the call's time in seconds, for the smoothing
	void Update(const SlCameraShakePerlinNoiseDef& def, float step, float scale, float& yaw, float& pitch, float& roll, float dt);  // 0x004A50B0

	float m_previousPitch; // +0x0
	float m_previousYaw; // +0x4
	float m_previousRoll; // +0x8
	float m_time; // +0xC
	float m_direction; // +0x10
};
