#pragma once

class SlCameraComponentFovDef;
class SlCameraSubject;

class SlCameraComponentFovInstance
{
public:
    void UpdateFOV(unsigned int, const SlCameraSubject*, const SlCameraComponentFovDef&, float);  // 0x004CB5C0
    void UpdateFOVDistance(float&, const SlCameraSubject*, const SlCameraComponentFovDef&);  // 0x004CB6E0

    float m_fov; // +0x0
};
