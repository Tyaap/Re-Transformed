#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Race_GameTypeArenaBase.h"

class RacePosition;
class Racer;
class RacerNavMarker;
class SeNodeBase;
namespace HUD { class Minimap_Item; }
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeJetSetTag : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeJetSetTag(); // 0x00779710
    virtual void Init() override; // 0x00777700
    virtual void LoadedInit() override; // 0x008A9F60
    virtual void Reset() override; // 0x00777BB0
    virtual void StartSetupLoad() override; // 0x007773A0
    virtual void SetupLoadInit() override; // 0x00777520
    virtual void OnPostIntegrate(float) override; // 0x00779480
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00776840
    virtual void UpdateGameOverCheck() override; // 0x007769A0
    virtual int EnableGameNodes(unsigned int) override; // 0x0077AA10
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007772B0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00777860
    virtual int GetInterestedInVehicularCollision() override; // 0x007A3F40
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x00777180
    virtual float GetAutoReloadTimeOverride() override; // 0x00777A10
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00778570
    virtual void ModeUpdate(float) override; // 0x007787D0

    void UpdateNavMarkers(float);

    void HostUpdate(float);  // 0x00776890 [file-fp]
    void DropSprayCan();  // 0x00776910
    void HUDUpdate(float, unsigned int);  // 0x00776A10
    void SetCentralString(char*);  // 0x00776EA0 [file-fp]
    void UpdateBeatNavMarkers(Racer*, RacerNavMarker*);  // 0x00776F10
    void UpdatePoliceNavMarkers(Racer*, RacerNavMarker*);  // 0x00777090 [fp-callees]
    // UpdateNavMarkers(float);  // 0x00777120
    Race_GameTypeJetSetTag();  // 0x007778D0
    // ~Race_GameTypeJetSetTag();  // 0x00777A20
    void CreateEntities();  // 0x00779750

    SePtr<SeNodeBase > m_canSpawns[8]; // +0x120
    SePtr<SeNodeBase > m_tagSpawns[8]; // +0x160
    ArenaObject m_tagMarkers[8]; // +0x1A0
    ArenaObject m_tagGraffiti[8]; // +0xEA0
    ArenaObject m_cans[8]; // +0x1BA0
    ArenaObject m_objectsB[4]; // +0x28A0
    unsigned int m_cansTakenMask; // +0x2F20
    unsigned int m_tagsMask; // +0x2F24
    int m_carrier; // +0x2F28
    int m_carriedCan; // +0x2F2C
    SlCollisionRay m_ray; // +0x2F30
    float m_carryTime; // +0x3180
    float m_unknown3184; // +0x3184
    float m_hostTimer; // +0x3188
    int m_numTags; // +0x318C
    int m_numCans; // +0x3190
    int m_tagsToWin; // +0x3194
    int m_numObjectsB; // +0x3198
    float m_carryDistance; // +0x319C
    float m_policeTimer; // +0x31A0
    float m_knockedTimer; // +0x31A4
    int m_knockedCan; // +0x31A8
    float m_timeLeft; // +0x31AC
    unsigned int m_lastWholeTimeLeft; // +0x31B0  Guessed: the name.
    unsigned char m_isActive; // +0x31B4  Guessed: the name.
    SlSimdMath::SlVector4 m_tagPosition; // +0x31C0
    int m_targetTimes[4][3]; // +0x31D0
    int m_openPanel; // +0x3200
    int m_introState; // +0x3204
    char m_unknown3208[0x4];
    int m_resultState; // +0x320C
    float m_resultTimer; // +0x3210
};
