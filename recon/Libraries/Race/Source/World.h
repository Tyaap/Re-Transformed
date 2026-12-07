#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlPhysics/Common/SlPhysics.h"

class AnimationManager;
class CameraManager;
class CarManager;
class DriverManager;
class GameAudioManager;
class GameEffectsManager;
class JumboMapInstanceNode;
class SeGraphNode;
class SeInstanceViewportOverlayNode;
class TrackManager;
class TrackSideObjectManager;
class TrafficManagerInstanceNode;
class WeaponManager;
namespace HUD { class HUDManager; }
namespace MiniMap { class MiniMapManager; }

class World : public SlPhysicsListener
{
public:
    virtual ~World(); // 0x006F6360
    virtual void OnPreIntegrate(float) override; // 0x006F5D20
    virtual void OnPostIntegrate(float) override; // 0x006F5D60
    virtual void OnPostUpdate() override; // 0x006F5E20

    World();

    void StopGame();  // 0x006F5BE0
    void PreUpdate(float);  // 0x006F5C00
    void Update(float);  // 0x006F5C20
    void PostUpdate(float);  // 0x006F5CE0
    void SynchronisedUpdate();  // 0x006F5D00
    void OnReset();  // 0x006F5E80
    // ~World();  // 0x006F5F80
    SePtr<SeInstanceViewportOverlayNode > GetViewportOverlayNodeInstance();  // 0x006F6230

    CarManager * m_pCarManager; // +0x4
    DriverManager * m_pDriverManager; // +0x8
    TrackManager * m_pTrackManager; // +0xC
    CameraManager * m_pCameraManager; // +0x10
    SePtr<SeGraphNode > m_pGraphNode; // +0x14
    TrackSideObjectManager * m_pTrackSideObjectManager; // +0x1C
    AnimationManager * m_pAnimationManager; // +0x20
    GameEffectsManager * m_pEffectsManager; // +0x24
    WeaponManager * m_pWeaponManager; // +0x28
    HUD::HUDManager * m_pHUDManager; // +0x2C
    GameAudioManager * m_pAudioManager; // +0x30
    MiniMap::MiniMapManager * m_pMiniMapManager; // +0x34
    char m_unknown38[0x4];
    TrafficManagerInstanceNode * m_pTrafficManager; // +0x3C
    JumboMapInstanceNode * m_pJumboMap; // +0x40
};
