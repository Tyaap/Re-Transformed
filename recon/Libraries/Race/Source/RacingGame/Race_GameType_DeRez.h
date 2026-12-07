#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"

namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class DeRezLine : public NavRacingLineTracker
{
public:
    DeRezLine();
    void Reset();  // 0x007A1900
    void Move(float);  // 0x007A1990 [scored]
    bool SetStartPos();  // 0x007A1C20 [scored]

    SlSimdMath::SlVector4 m_position; // +0x1D0
    SlSimdMath::SlVector4 m_velocity; // +0x1E0
    float m_fadeTime; // +0x1F0
    float m_speed; // +0x1F4
    float m_unknown1F8; // +0x1F8
    float m_trackWidth; // +0x1FC
    float m_slowTime; // +0x200
    float m_slowFactor; // +0x204
    SlSimdMath::SlVector4 m_crossSection; // +0x210
    SlSimdMath::SlVector4 m_trackDir; // +0x220
    SlSimdMath::SlVector4 m_trackUp; // +0x230
};

#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class RacePosition;
class SeDefinitionNode;
class SlXMLAttribute;

class Race_GameTypeDeRez : public Race_GameTypeTrackBase
{
public:
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x007A1BF0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007984F0
    virtual int EnableGameNodes(unsigned int) override; // 0x007A1490
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007A1EB0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A9BC0
    virtual void ModeUpdate(float) override; // 0x007A2D50

    SeDefinitionNode * FindObjectDefinition(const char *);
    void SetupMines();
    void SetupTrackObjectsByLap(SePtr<SeInstanceNode >, unsigned int);

    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x007A12E0
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x007A1440
    void CheckRacerElimination(unsigned int);  // 0x007A14C0 [scored]
    void UpdateTrackObjects();  // 0x007A1560
    float GetderezDistance(unsigned int);  // 0x007A1720
    void CheckObjectCollision();  // 0x007A1790
    unsigned int AddPhantomForType(GameTypeRace_Trigger*, int, const char*);  // 0x007A1870
    Race_GameTypeDeRez();  // 0x007A1D00 [vtable-ref]
    // ~Race_GameTypeDeRez();  // 0x007A1DD0
    void TriggerMine(unsigned int, SlSimdMath::SlMatrix4&);  // 0x007A1FC0
    void UpdateDeRezLine(float);  // 0x007A2170 [file-fp]
    void TriggerMineWave(float);  // 0x007A21E0
    // FindObjectDefinition(const char*);  // 0x007A2400
    // SetupTrackObjectsByLap(SePtr<SeInstanceNode>, unsigned int);  // 0x007A24A0
    int SetupTrackObjectsByFolder(char*);  // 0x007A2840
    void UpdateTrackObstacles(float);  // 0x007A2950 [scored]
    // SetupMines();  // 0x007A2B60

    DeRezLine m_line; // +0x120
    unsigned char m_started; // +0x360
    unsigned char m_nodesOn; // +0x361
    unsigned int m_numObjects; // +0x364
    int m_objectsReady; // +0x368
    float m_swayPhase; // +0x36C
    float m_mineTimer; // +0x370
    GameTypeRace_Trigger m_objects[256]; // +0x380
    GameTypeRace_Trigger m_mines[64]; // +0x56380
};
