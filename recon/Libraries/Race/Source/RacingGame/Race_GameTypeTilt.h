#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

#include "Race_GameTypeArenaBase.h"

class RacePosition;
class Racer;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour). The bomb of the Tilt arena mode in m_state; Waiting / Spawning / Carried / Over kept from the old file-local consts.
enum TiltBombState
{
    TiltBombState_Delay = 1,  // the spawn delay runs
    TiltBombState_Waiting = 2,  // spawned, on the ground for a racer to take
    TiltBombState_SpawnSent = 3,  // the spawn event is sent
    TiltBombState_Spawning = 4,  // the spawn event arrived
    TiltBombState_Carried = 5,  // the fuse runs; at 0 it explodes and the delay starts again
    TiltBombState_Over = 6,
};

class Race_GameTypeTilt : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeTilt(); // 0x00794F40
    virtual void Init() override; // 0x0078FAD0
    virtual void Reset() override; // 0x00793990
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00793B90
    virtual void UpdateGameOverCheck() override; // 0x00793A60
    virtual int EnableGameNodes(unsigned int) override; // 0x00794D20
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x00794730
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007952C0
    virtual int GetInterestedInVehicularCollision() override; // 0x007A3F40
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x00793A80
    virtual void ModeUpdate(float) override; // 0x00794920
    virtual void OnNetMessage_RaceModePosn(int, SlSimdMath::SlVector4&); // 0x00794B50
    virtual void UpdateNavigationMarkers(); // 0x00793EE0

    void Completed();  // 0x00793A00 [fp-callees]
    void Explode(int);  // 0x00793D40
    void SetBombHolder(unsigned int);  // 0x00793DD0 [scored]
    void SetTargetToClosest();  // 0x007941E0
    void HostUpdate(float);  // 0x00794310
    Race_GameTypeTilt();  // 0x00794790
    // ~Race_GameTypeTilt();  // 0x00794850
    void RemoveObject();  // 0x00794F10
    void CreateObject();  // 0x00794F80
    void Spawn(int);  // 0x007950F0

    SePtr<SeInstanceTransformNode > m_spawnNodes[8]; // +0x120
    SePtr<SeInstanceTransformNode > m_pObjectNode; // +0x160
    SlCollisionRay m_ray; // +0x170
    ArenaNavObject m_navigation; // +0x3C0
    char m_unknown690[0x10];
    TiltBombState m_state; // +0x6A0
    int m_bombHolder; // +0x6A4
    int m_holder; // +0x6A8
    int m_spawnPointCount; // +0x6AC
    int m_lastSpawn; // +0x6B0
    int m_spawnPoint; // +0x6B4
    int m_explosionsLeft; // +0x6B8
    int m_closestIndex; // +0x6BC
    float m_fuse; // +0x6C0
    float m_spawnDelay; // +0x6C4
    float m_retargetTimer; // +0x6C8
    float m_chaseSpeed; // +0x6CC
    char m_unknown6D0[0x10]; // up to the class size 0x6E0
};
