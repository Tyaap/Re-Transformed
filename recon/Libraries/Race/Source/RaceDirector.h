#pragma once
#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/AIProfileTypes.h"

class Inventory;
class Message;
class Racer;

class WeaponsBehaviourManager : public MessageReceiver
{
public:
    virtual void OnMsg(Message*) override; // 0x00819A40

    WeaponsBehaviourManager();  // 0x00766980
    // ~WeaponsBehaviourManager();  // 0x00766A00
    void Reset();  // 0x00819A50 [file-fp]
    void Update();  // 0x00819A60

    Racer * m_pRacer; // +0x14
    Inventory * m_pInventory; // +0x18
    AIProfile_Weapons * m_pProfile; // +0x1C
    StateMachine m_stateMachine; // +0x20
};

#include "AIProfileTypes.h"
#include "MessageReceiver.h"

class RaceDirector : public MessageReceiver
{
public:
    virtual ~RaceDirector(); // 0x00766FE0
    virtual void OnMsg(Message*) override; // 0x00766C90

    AIProfile_Opponent *GetOpponentProfileForRacer(int);
    float GetCatchupBandSkill(const AIProfile_Opponent *, int, int, float, float);
    static float ms_fMaxSkill;  // 0x00B8803C
    static float ms_fMinSkill;  // 0x00B87F7C
    static void *m_ExposedGroupHandle;  // 0x00C49E98
    static char m_ExposedGroupName[64];  // 0x00C49EA0
    static int ms_bDebugRender;  // 0x00C49EE0
    static int ms_bDisableAIWeapons;  // 0x00C49EE4
    static int ms_bDisableAroundHumanClamp;  // 0x00C49EF4
    static int ms_bForceClampAISkill;  // 0x00C49EE8
    static int ms_bForceRunRaceDirector;  // 0x00C49EF0
    static int ms_bForceAIShortestRoute;  // 0x00C49EEC

    RaceDirector();  // 0x00766A60
    // ~RaceDirector();  // 0x00766B00
    int GetOpponentIndex(int);  // 0x00766B70
    // GetOpponentProfileForRacer(int);  // 0x00766C50 [scored]
    // GetCatchupBandSkill(const AIProfile_Opponent*, int, int, float, float);  // 0x00766D60
    float GetRawAggro(int);  // 0x00766E80
    float GetAggroValue(int);  // 0x00766E90 [scored]
    void OnStop();  // 0x00767080 [scored]
    static void ExposeValues();  // 0x007670E0
    void SetCurrentGame(unsigned int);  // 0x00767280 [fp-callees]
    void UpdateCatchup(float);  // 0x00767450
    void OnUpdate(float);  // 0x007680D0

    AIProfile_Game * m_pGame; // +0x14
    const AIProfile_CatchupSegment * m_pNodes[11]; // +0x18
    const AIProfile_CatchupZone * m_pBands[11]; // +0x44
    const AIProfile_CatchupZoneContainer * m_pBandLists[11]; // +0x70
    float m_bandTimes[11]; // +0x9C
    float m_aggro[11]; // +0xC8
    WeaponsBehaviourManager m_weaponManagers[10]; // +0xF4
    float m_raceTime[11]; // +0x52C
    float m_progress[11]; // +0x558
    float m_nextNodeAt[11]; // +0x584
    float m_bandCooldown[11]; // +0x5B0
    float m_nodeDelta[11]; // +0x5DC
    float m_skill[11]; // +0x608
    float m_markerTimer[11]; // +0x634
    float m_topSpeed[11]; // +0x660
    int m_rival; // +0x68C
    int m_rivalProfile; // +0x690
};
