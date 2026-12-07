#pragma once
#include "SlCore/Common/SlColour.h"
#include "NameTagSumoToolHashes.h"
#include "CSizedStringGen.h"
#include "HUDObject.h"
#include "Libraries/Race/Source/HUDObjectID.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "Libraries/Race/Source/RacingGame/ScreenMarkerBase.h"

class CurrentKeyFrameState;
class Racer;
class RacerInfo;
namespace HUD { class NameTagParams; }

namespace HUD {
class HUDObject_NameTag : public HUD::HUDObject
{
public:
    virtual ~HUDObject_NameTag(); // 0x00853D30
    virtual void Reset() override; // 0x008530D0
    virtual void Update(float) override; // 0x00853520
    virtual void Hide(unsigned int) override; // 0x00852F80
    virtual void Show(unsigned int) override; // 0x00852FA0

    float GetGamerTagBGSizeRatio(const HUD::NameTagParams&);  // 0x00852EA0
    void Refresh();  // 0x00852F70
    void ResetState();  // 0x00853010
    void SetName(const char*);  // 0x008530E0
    void UpdateAllstar(unsigned int);  // 0x00853260 [fp-callees]
    void UpdateLockOn(const HUD::NameTagParams&);  // 0x00853420 [const]
    static void OffsetXYByRotation(float, float, float, float, void*, float*, float*);  // 0x00853630
    void OverrideColour(HUD::ObjectID, const SlColour<0, 1, 2, 3>&) const;  // 0x008539C0
    void OverrideScale(HUD::ObjectID, float) const;  // 0x00853A40 [file-fp]
    void OverrideAlpha(HUD::ObjectID, float) const;  // 0x00853AB0
    void OverrideRotation(HUD::ObjectID, float) const;  // 0x00853B50
    HUDObject_NameTag(const char*, unsigned int, HUD::ObjectID, const HUD::NameTagSumoToolHashes&);  // 0x00853C50 [scored]
    void SetRacer(Racer*);  // 0x00853DF0 [fp-callees]
    void SetRacerInfo(int, const char*);  // 0x00853EB0
    void UpdateIcon(const HUD::NameTagParams&);  // 0x00853EF0 [const]
    void UpdateGamerTag(const HUD::NameTagParams&);  // 0x008542B0 [const]
    void UpdateLives(const HUD::NameTagParams&);  // 0x008544F0
    static void GetScreenSpacePositions(float&, float&, void*, Racer*, int, HUD::ObjectID);  // 0x00854970
    void UpdateMainObject(const HUD::NameTagParams&, CurrentKeyFrameState*);  // 0x00854B50 [fp-callees]
    void SetParams(const HUD::NameTagParams&);  // 0x00855240 [fp-callees]

    HUD::NameTagSumoToolHashes m_hashes; // +0x2C
    CSizedStringGen m_nameText; // +0x74
    Racer * m_pRacer; // +0x88
    RacerInfo * m_pRacerInfo; // +0x8C
    float m_minWidth; // +0x90
    float m_backgroundRatio; // +0x94
    float m_tagAlpha; // +0x98
    float m_fullNameWidth; // +0x9C
    int m_refresh; // +0xA0
    unsigned int m_current; // +0xA4
    unsigned int m_currentWeapon; // +0xA8
    unsigned int m_count; // +0xAC
    unsigned int m_has; // +0xB0
    unsigned int m_lockMissing; // +0xB4
    float m_nameChars; // +0xB8
    float m_alpha; // +0xBC
    int m_lifeBlink[3]; // +0xC0
    float m_blinkTimer[3]; // +0xCC
    float m_fade; // +0xD8
    SlColour<0, 1, 2, 3> m_plainColour; // +0xDC
    unsigned int m_nameColour; // +0xE0
    // Guessed: the names. m_allstarState: the all star badge off, its ON animation, its loop, its OFF animation.
    enum
    {
        kAllstar_Off = 0,
        kAllstar_On = 1,
        kAllstar_Loop = 2,
        kAllstar_GoingOff = 3
    };

    int m_allstarState; // +0xE4
    unsigned int m_visible; // +0xE8
};
}

namespace HUD { class NavTagParams; }

namespace HUD {
class HUDObject_NavTag : public HUD::HUDObject
{
public:
    HUDObject_NavTag(const char*, unsigned int, HUD::ObjectID, HUD::ObjectID, HUD::ObjectID, HUD::ObjectID);  // 0x00852FC0 [vtable-ref]
    void SetMarkerColour(const SlColour<0, 1, 2, 3>&);  // 0x00853BC0
    void SetParams(const HUD::NavTagParams&);  // 0x00854F00 [callers2]

    int m_icon; // +0x2C
    int m_marker; // +0x30
    int m_markerOutline; // +0x34
};
}

// Base class given by hand (docs/Overrides.csv).
namespace HUD {
class NameTagParams : public HUD::ScreenMarkerBase
{
public:
    NameTagParams();  // 0x00852E80

    Racer * m_pRacer; // +0x40
    RacerInfo * m_pRacerInfo; // +0x44
    ::eDriveMode m_driveMode; // +0x48
    int m_weapon; // +0x4C
    int m_occluded; // +0x50
    unsigned int m_lives; // +0x54
    unsigned int m_maxLives; // +0x58
    int m_showLifeBar; // +0x5C
    int m_fadeIn; // +0x60
    int m_targeted; // +0x64
    unsigned int m_numLockOns; // +0x68
    int m_visible; // +0x6C
    int m_locked; // +0x70
    unsigned int m_allstar; // +0x74
    float m_iconScale; // +0x78
    float m_spin; // +0x7C
};
}
