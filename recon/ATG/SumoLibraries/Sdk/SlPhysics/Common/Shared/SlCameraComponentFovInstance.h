#pragma once

class SlCameraComponentFovDef;
class SlCameraSubject;

class SlCameraComponentFovInstance
{
public:
	void UpdateFOV(unsigned int reset, const SlCameraSubject* subject, const SlCameraComponentFovDef& def, float dt);  // 0x004CB5C0
	void UpdateFOVDistance(float& distance, const SlCameraSubject*, const SlCameraComponentFovDef& def);  // 0x004CB6E0

	float m_fov; // +0x0
};
