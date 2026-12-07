#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class Race_GameTypePanza;
class SeInstanceSplineNode;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class Panza_WaveObject : public GameTypeRace_Trigger
{
public:
    // the enemy's state (m_state): Update runs the Update_* function of each (guessed names, after those functions; 4 (asked for on a hit; SetBehaviour keeps the state then) only moves, 6: hidden)
    enum State
    {
        kState_Init = 0,
        kState_Introduce = 1,
        kState_Fight = 2,
        kState_Escape = 3,
        kState_Hit = 4,
        kState_Die = 5,
        kState_Hidden = 6
    };

    // m_playState: kWaveState_Unused until the pool sets the object up, then kWaveState_Inactive (pooled) or
    // kWaveState_InPlay. Guessed: the names.
    enum
    {
        kWaveState_Unused = 0,
        kWaveState_Inactive = 1,
        kWaveState_InPlay = 2
    };

    void SetupProjectileFromEnemy(int, int);
    void OnCreate(int, int);
    void Update_Init(float);
    void Update_Fight(float);
    void Update_Escape(float);
    void Update_Die(float);  // 0x007ACE50 folded into AllStarMechanics_WaveObject::Deactivate on PC
    void Move(float);
    ~Panza_WaveObject();  // 0x007A8B20
    Panza_WaveObject();  // 0x007AB8E0
    float GetSplineLength(SeInstanceSplineNode*);  // 0x0089BCB0
    // SetupProjectileFromEnemy;  // 0x0089BCC0
    void FaceTarget(const SlSimdMath::SlVector4&, float, bool);  // 0x0089BD30
    SlSimdMath::SlVector4 & MoveHomingToTarget(SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, float);  // 0x0089C090
    void CheckHitByWeapon();  // 0x0089C320
    void SetupProjectileTarget(unsigned int);  // 0x0089C390 [file-fp]
    // OnCreate;  // 0x0089C450
    void SetBehaviour(int);  // 0x0089C5A0
    void FightGrunt(float);  // 0x0089C790 [callers2]
    void MoveBullet(float);  // 0x0089C980 [fp-callees]
    void MoveSpline(float);  // 0x0089CA70
    void Update_Introduce(float);  // 0x0089CD00
    void Update(float);  // 0x0089CD60

    Race_GameTypePanza * m_pMode; // +0x560
    int m_created; // +0x564
    int m_hideDelay; // +0x568
    int m_state; // +0x56C
    int m_slot; // +0x570
    int m_flags; // +0x574
    float m_speed; // +0x578
    SlSimdMath::SlVector4 m_direction; // +0x580
    unsigned int m_target; // +0x590
    int m_column; // +0x594
    float m_timer; // +0x598
    float m_wait; // +0x59C
    float m_shotTimer; // +0x5A0
    int m_lives; // +0x5A4
    int m_scoreValue; // +0x5A8
    int m_bursts; // +0x5AC
    int m_shots; // +0x5B0
    float m_burstDelay; // +0x5B4
    int m_numBursts; // +0x5B8
    float m_shotDelay; // +0x5BC
    int m_numShots; // +0x5C0
    int m_homing; // +0x5C4
    float m_projectileSpeed; // +0x5C8
    float m_turnSpeed; // +0x5CC
    float m_acceleration; // +0x5D0
    float m_life; // +0x5D4
    int m_damage; // +0x5D8
    unsigned int m_splineUid; // +0x5DC
    float m_splineTimer; // +0x5E0
    float m_splineSpeed; // +0x5E4
};
