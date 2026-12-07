#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"
#include "SeSceneGraph/Common/SeTransform.h"

class Race_GameTypeAllStarsMechanic;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
// Guessed: the names (behaviour). The kind of an All-Stars wave object, in m_type (names kept from the old file-local consts).
enum AllStarsWaveType
{
    AllStarsWaveType_Grunt = 0,
    AllStarsWaveType_Bullet = 1,
    AllStarsWaveType_Ghost = 2,
};

class AllStarMechanics_WaveObject : public GameTypeRace_Trigger
{
public:
    // m_playState: kWaveState_Unused until the pool sets the object up, then kWaveState_Inactive (pooled) or
    // kWaveState_InPlay. Guessed: the names.
    enum
    {
        kWaveState_Unused = 0,
        kWaveState_Inactive = 1,
        kWaveState_InPlay = 2
    };

    // Guessed: the names. The behaviour of a wave object, in m_behaviour (SetBehaviour).
    enum { kBehaviour_Start = 0, kBehaviour_Wait = 1, kBehaviour_Attack = 2, kBehaviour_Leave = 3, kBehaviour_Hit = 4, kBehaviour_Done = 5, kBehaviour_Inactive = 6 };
    void SetBehaviour(int);
    void CheckHitByWeapon();  // 0x0089C320 folded into Panza_WaveObject::CheckHitByWeapon on PC
    SeInstanceTransformNode *GetNode() const { return static_cast<SeInstanceTransformNode *>(m_node.Get()); }
    void FaceTarget(SlSimdMath::SlVector4&, float, bool);  // 0x007ABF30
    SlSimdMath::SlVector4 GetTargetAhead(float, float, float);  // 0x007AC290
    void OnCreate();  // 0x007ACD80
    void Deactivate(float);  // 0x007ACE50
    // SetBehaviour;  // 0x007ACED0 [scored]
    void FightGrunt(float);  // 0x007AD090
    void FightGhost(float);  // 0x007AD1A0
    SlSimdMath::SlVector4 MoveToTarget(SlSimdMath::SlVector4&, float);  // 0x007AE770
    void MoveBullet(float);  // 0x007AE900 [scored]
    void MoveGhost(float);  // 0x007AEA10
    void MoveGrunt(float);  // 0x007AEAF0
    void WaitToAttack(float);  // 0x007AEB90

    Race_GameTypeAllStarsMechanic * m_pMode; // +0x560
    unsigned int m_place; // +0x564
    int m_hideDelay; // +0x568
    int m_behaviour; // +0x56C
    AllStarsWaveType m_type; // +0x570
    float m_timer; // +0x574
    char m_unknown578[0x4];
    int m_unknown57C; // +0x57C
    unsigned int m_hitFlags; // +0x580
    float m_speed; // +0x584
};
