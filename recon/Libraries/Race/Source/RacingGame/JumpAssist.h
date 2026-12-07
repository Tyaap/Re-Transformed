#pragma once

namespace Siff { namespace NavData { class NavTrackMarker; }}

class Racer;
class SlXMLAttribute;
namespace SlSimdMath { class SlVector4; }

class JumpAssist
{
public:
    virtual ~JumpAssist(); // 0x007D6D40

    static float ms_fGravityIncreaseDeadzone;  // 0x00B91030
    static float ms_fGravityIncreaseScale;  // 0x00B91034
    static float ms_fJumpTimeOut;  // 0x00B90EFC
    static float ms_fMaxGravityScale;  // 0x00B9102C
    static float ms_fMaxSpeedLoss;  // 0x00B90FBC
    static float ms_fMinGravityScale;  // 0x00B91028

    JumpAssist(Racer*);  // 0x007D6AC0
    void CheckForJump(float);  // 0x007D6AF0
    static void Serialise(SlXMLAttribute*, unsigned int);  // 0x007D6C10
    void UpdateGravityScale(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int*);  // 0x007D6D80
    void ProcessJump(float);  // 0x007D6FE0
    void Update(float);  // 0x007D7250

    Racer * m_pRacer; // +0x4
    Siff::NavData::NavTrackMarker * m_pMarker; // +0x8
    float m_speed; // +0xC
    float m_timeOut; // +0x10
    float m_height; // +0x14
    int m_assisting; // +0x18
};
