#pragma once
#include "TabletSetup.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerSetup.h"
#include "Libraries/Race/Source/MiniMapSetup.h"
#include "Libraries/Race/Source/RacingGame/WarningIndicatorService.h"
#include "MiniMapSetupRecord.h"
#include "HUDSetupToggle.h"

class HUDSetup
{
public:
    HUDSetup();  // 0x00803920
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x00803AC0

    float m_unknown0; // +0x0
    float m_unknown4; // +0x4
    float m_unknown8; // +0x8
    unsigned int m_unknownC; // +0xC
    unsigned int m_unknown10; // +0x10
    unsigned int m_unknown14; // +0x14
    unsigned int m_unknown18; // +0x18
    unsigned int m_unknown1C; // +0x1C
    unsigned int m_unknown20; // +0x20
    float m_unknown24; // +0x24
    float m_unknown28; // +0x28
    unsigned int m_unknown2C; // +0x2C
    float m_unknown30; // +0x30
    float m_unknown34; // +0x34
    unsigned int m_unknown38; // +0x38
    float m_unknown3C; // +0x3C
    float m_unknown40; // +0x40
    unsigned int m_unknown44; // +0x44
    float m_reticuleSize; // +0x48
    unsigned int m_reticuleDebugRender; // +0x4C
    float m_reticuleTargetLostFeedbackDelay; // +0x50
    float m_rangeMin; // +0x54
    float m_rangeMax; // +0x58
    float m_reticuleTargetSize; // +0x5C
    float m_homingBoltTargetLostFeedbackDelay; // +0x60
    MiniMapSetupRecord m_miniMap; // +0x64
    RacerMarkers::RacerMarkerSetup m_racerMarkers; // +0x120
    WarningIndicatorSetup m_warningIndicator; // +0x184
    HUD::TabletSetup m_tablet; // +0x1B4
    HUDSetupToggle m_showTouchSetup; // +0x320
    HUDSetupToggle m_showTiltSetup; // +0x328
    HUDSetupToggle m_hideTiltUI; // +0x330
    HUDSetupToggle m_showTiltAndTouchSetup; // +0x338
};
