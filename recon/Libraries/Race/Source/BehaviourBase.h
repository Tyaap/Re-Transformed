#pragma once
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "StateBase.h"
#include "MessageReceiver.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"

namespace Siff { namespace NavData { class NavTrackMarker; }}

class ControlScheme;
class Inventory;
class Message;
class NavRacingLineTracker;
class Racer;
class SlGamepad;
namespace SlSimdMath { class SlVector4; }

// base MessageReceiver at +0x10
class BehaviourBase : public StateBase, public MessageReceiver
{
public:
    virtual ~BehaviourBase(); // 0x0088E250
    virtual void OnEnter() override; // 0x0088D6D0
    virtual void OnUpdate() override; // 0x0088D710
    virtual void Reset(); // 0x0088D700
    virtual void UpdateControls(); // 0x0075B850

    SlSimdMath::SlVector4 GetMatchingPointAcrossTrack(const NavRacingLineTracker *tracker, const SlSimdMath::SlVector4 &point, const SlSimdMath::SlVector4 &target);
    virtual void OnMsg(Message *message) override;

    void UpdateCameras(const ControlScheme*, SlGamepad*);  // 0x0088D720
    void UpdateDebugControls(const ControlScheme*, SlGamepad*);  // 0x0088D800
    Siff::NavData::NavTrackMarker * CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType, unsigned int);  // 0x0088D8F0
    void ZeroControls();  // 0x0088DAD0 [fp-callees]
    void ProcessFruitMachine();  // 0x0088DB70 [callgraph3]
    // GetMatchingPointAcrossTrack(const NavRacingLineTracker*, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0088DEE0
    BehaviourBase();  // 0x0088DFD0
    // ~BehaviourBase();  // 0x0088E0A0
    void FixMaxSpeedMps(float, unsigned int);  // 0x0088E480

    unsigned int m_mode; // +0x24
    Racer * m_pRacer; // +0x28
    NavRacingLineTracker * m_pTracker; // +0x2C
    NavObjectCluster m_navCluster; // +0x30
    Inventory * m_pInventory; // +0xB4
    int m_freeCamAllowed; // +0xB8
};
