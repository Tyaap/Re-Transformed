#pragma once

class SlCameraComponentCommon;
class SlCameraComponentTargetSlideDef;
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentTargetSlideInstance
{
public:
    void Update(const SlCameraComponentCommon&, SlSimdMath::SlVector4&, const SlCameraComponentTargetSlideDef&);  // 0x004D9F10

    float m_offset[4]; // +0x0
};
