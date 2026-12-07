#pragma once
#include "AnimList.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/StateBase.h"

class AnimationControllerStream;

class GameState_Viewer : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0083F4F0
    virtual void OnUpdate() override; // 0x0083DFA0
    virtual void OnSynchronisedUpdate() override; // 0x0083F930
    virtual void OnExit() override; // 0x0083D440

    void HideCars();  // 0x0083D520
    void ShowCars();  // 0x0083D6A0
    void SetupTooltips();  // 0x0083D760
    bool AnimExists(GenHashTable_AnimationHashes, const char**);  // 0x0083D890 [file-fp]
    GameState_Viewer();  // 0x0083D920 [vtable-ref]
    void PlayAnim(int, bool, bool);  // 0x0083D9C0
    void CreateAnimList();  // 0x0083DBD0
    void UpdateVehiclePositions();  // 0x0083E2B0
    void SetTrackDisplay(int);  // 0x0083E9A0
    void UpdateDebugRaceControls();  // 0x0083EAC0

    unsigned char m_tooltipsOn; // +0x10
    unsigned char m_vehicleMode; // +0x11
    unsigned short m_unknown12; // +0x12
    int m_selectedRacer; // +0x14
    int m_displayedRacers; // +0x18
    int m_cycleMode; // +0x1C
    int m_transforming; // +0x20
    int m_cursor; // +0x24
    AnimList * m_pAnimList; // +0x28
    AnimList m_vehicleLists[128]; // +0x2C
    AnimList m_driverLists[128]; // +0x42C
    AnimationControllerStream * m_pDriverStream; // +0x82C
    AnimationControllerStream * m_pAltDriverStream; // +0x830
    AnimationControllerStream * m_pVehicleStream; // +0x834
    int m_crowdTimer; // +0x838
};
