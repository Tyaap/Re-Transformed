#pragma once
#include "AllStarRacerSetup.h"
#include "SlCore/Common/SlColourf.h"

class SlXMLAttribute;

namespace AllStar {
class AllStarSetup
{
public:
    AllStarSetup();  // 0x006D01A0
    static __declspec(align(16)) AllStar::AllStarSetup m_defaultSetup;  // 0x00BCFA70
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x006CF4A0
    // AllStarSetup();  // 0x006D01A0

    unsigned int m_unknown0; // +0x0
    unsigned int m_unknown4; // +0x4
    float m_allStarDuration; // +0x8
    float m_triggerDuration; // +0xC
    float m_introDuration; // +0x10
    float m_autoDriveTime; // +0x14
    float m_outroDurationStage1; // +0x18
    float m_outroDurationStage2; // +0x1C
    float m_outroAutoDriveTime; // +0x20
    float m_unknown24; // +0x24
    float m_cameraBlend; // +0x28
    unsigned int m_unknown2C; // +0x2C
    SlColourfRGBA m_unknown30; // +0x30
    SlColourfRGBA m_unknown40; // +0x40
    float m_effectFadeInSpeed; // +0x50
    float m_effectFadeOutSpeed; // +0x54
    unsigned int m_enableTrackWallCollisions; // +0x58
    unsigned int m_useBoost; // +0x5C
    unsigned int m_useBoostCameraEffects; // +0x60
    float m_brakingAssist; // +0x64
    float m_brakingAssistLookAhead; // +0x68
    float m_brakingAssistDuration; // +0x6C
    float m_cornerSeverity[3]; // +0x70
    unsigned int m_useTrackOrientedEffects; // +0x7C
    unsigned int m_forceTransformIntoPlane; // +0x80
    unsigned int m_autoDrive; // +0x84
    float m_cameraEffectMinSpeed; // +0x88
    float m_cameraEffectMaxSpeed; // +0x8C
    float m_unknown90; // +0x90
    float m_unknown94; // +0x94
    float m_topSpeedMulLand; // +0x98
    float m_topSpeedMulWater; // +0x9C
    float m_topSpeedMulAir; // +0xA0
    AllStar::AllStarRacerSetup m_racers[35]; // +0xB0
};
}
