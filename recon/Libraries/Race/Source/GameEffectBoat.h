#pragma once
#include "SeCore/Common/SePtr.h"
#include "ManagedParticleSystem.h"

class GameEffectBoatWaterDriftSpray;
class GameEffectBoatWaterJet;
class GameEffectParticleSystem;
class Racer;
class SeInstanceEntityNode;
class SeInstanceTransformNode;
class WaterTrail;

class GameEffectBoat
{
public:
    void ToggleAirEffects(unsigned int);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by RacerEffects)
    void ToggleLandEffects(unsigned int);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by RacerEffects)
    void UpdatePostIntegrate(float);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by RacerEffects)
    void Reset();  // 0x00880200
    void Update(float);  // 0x00880270
    void ToggleBoatEffects(unsigned int);  // 0x008805E0
    void Destroy();  // 0x00880710
    GameEffectBoat();  // 0x008807C0
    ~GameEffectBoat();  // 0x008808B0
    void Init(Racer*);  // 0x00880990

    Racer * m_pRacer; // +0x0
    unsigned int m_initialised; // +0x4
    float m_airTime; // +0x8
    ::WaterTrail * m_pWaterTrail; // +0xC
    GameEffectBoatWaterJet * m_pExhaust; // +0x10
    GameEffectBoatWaterJet * m_pSpray; // +0x14
    GameEffectBoatWaterDriftSpray * m_pDriftSpray; // +0x18
    GameEffectParticleSystem * m_pRipples[2]; // +0x1C
    ManagedParticleSystem m_smallSplashes[2]; // +0x24
    ManagedParticleSystem m_splashes[2]; // +0x5C
    ManagedParticleSystem m_trail; // +0x94
    SePtr<SeInstanceEntityNode > m_pSmallSplashEntity; // +0xB0
    SePtr<SeInstanceEntityNode > m_pSplashEntity; // +0xB8
    SePtr<SeInstanceTransformNode > m_sprayNodes[2]; // +0xC0
};
