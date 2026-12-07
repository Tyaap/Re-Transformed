#pragma once
#include "ScoringMoveQueue.h"
#include "ScoringMove.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Message;
class Racer;
class WeaponLaunchProperties;
class WeaponObject;
namespace SMS { class MsgParam; }

class ScoringMoveService : public ServiceBase
{
public:
    virtual ~ScoringMoveService(); // 0x007C7AA0
    virtual void OnMsg(Message*) override; // 0x007CC970
    virtual void InitialiseService(); // 0x007C7660
    virtual void SetServiceObject(void*); // 0x00609E50
    virtual void UpdateService(float); // 0x007D1F40
    virtual void SynchronisedUpdateService(); // 0x0075B850
    virtual void Render(); // 0x0075B850

    void AddScoringMove(ScoringMove::Move move, float scale, unsigned int eventTypes, int value);  // 0x007C7DE0

    void SetPositionOfLastBee(float, int);  // 0x007C7410
    int GetScoreB() const;  // 0x007C7430
    int GetScoreA() const;  // 0x007C7440
    int GetTotalScore() const;  // 0x007C7450
    void Reset();  // 0x007C7470
    void HandleCrash();  // 0x007C7670
    void OnHitByWeapon(const WeaponObject&, Racer*);  // 0x007C7720 [fp-callees]
    void TriggerAudienceReaction(const ScoringMove&);  // 0x007C7800 [file-fp]
    static int GetNumberOfHumanPlayers();  // 0x007C7850 [file-fp]
    void ProcessQueue(float);  // 0x007C7AE0 [file-fp]
    void UpdateCrashMonitor(float);  // 0x007C7BF0 [fp-callees]
    void PlayScoringMoveVO(int);  // 0x007C7D20
    // AddScoringMove(::ScoringMove::Move, float, unsigned int, int);  // 0x007C7DE0
    void DisableJump(unsigned int);  // 0x007C7F80
    void HandleOvertake(Racer*);  // 0x007C80F0
    void OnMyWeaponHit(const WeaponObject&, Racer*);  // 0x007C9440
    void HandleWeaponHitRacer(const WeaponObject&, const Racer&);  // 0x007CB480 [file-fp]
    void HandleWeaponHitWeapon(const WeaponObject&, const WeaponObject&);  // 0x007CB4C0
    void HandleStunt(unsigned int, const unsigned int*);  // 0x007CB7D0
    void HandleWeaponFire(const WeaponLaunchProperties&);  // 0x007CC4F0
    void HandleWarped(unsigned int);  // 0x007CC650
    ScoringMove PopResultsMove();  // 0x007CC880
    ScoringMoveService();  // 0x007CC8D0
    void UpdateInFirstPlaceTimer(float);  // 0x007CD6A0
    void UpdateJumpTimer(float);  // 0x007CDAD0 [scored]
    void UpdateBoostTimer(float);  // 0x007CDFA0
    void UpdateChallenges();  // 0x007CE280
    void HandleMessage(int, const SMS::MsgParam*, unsigned int);  // 0x007CE3E0

    Racer * m_pRacer; // +0x14
    ScoringMoveQueue m_queues[4]; // +0x18
    float m_queueTimers[3]; // +0x39B8
    int m_lastHitIsMine; // +0x39C4
    int m_lastHitTime; // +0x39C8
    float m_overtakeTimer; // +0x39CC
    float m_firstPlaceTimer; // +0x39D0
    float m_boostTimer; // +0x39D4
    int m_overtakeChain; // +0x39D8
    unsigned int m_boostOvertakes; // +0x39DC
    int m_flag40Overtakes; // +0x39E0
    int m_hitFlag; // +0x39E4
    Racer * m_pLastAttacker; // +0x39E8
    float m_hitTimer; // +0x39EC
    int m_leaderReached; // +0x39F0
    char m_secondReached; // +0x39F4
    char m_thirdReached; // +0x39F5
    int m_inFirstPlace; // +0x39F8
    int m_timesInFirstPlace; // +0x39FC
    int m_hitsTaken[3]; // +0x3A00
    int m_crashes[3]; // +0x3A0C
    int m_respots[3]; // +0x3A18
    float m_crashCooldown; // +0x3A24
    float m_sinceFirstPlaceHit; // +0x3A28
    float m_comboMultiplier; // +0x3A2C
    short m_unknown3A30; // +0x3A30
    char m_unknown3A32; // +0x3A32
    int m_scores[3]; // +0x3A34
    int m_swarmHits[3]; // +0x3A40
    char m_boostAwarded[2]; // +0x3A4C
    int m_areaWeaponType; // +0x3A50
    char m_firstPlaceAwarded[3]; // +0x3A54
    float m_lastPickupValue; // +0x3A58
    char m_challengeAwarded; // +0x3A5C
    int m_hitChain[3]; // +0x3A60
    unsigned char m_hitChainCount; // +0x3A6C
    unsigned char m_swarmHitCount; // +0x3A6D
    unsigned char m_mostRacersHit; // +0x3A6E
    unsigned char m_areaWeaponFlag; // +0x3A6F
    unsigned int m_stuntCombo; // +0x3A70
    float m_stuntComboTimer; // +0x3A74
    float m_areaWeaponTimer; // +0x3A78
    float m_airTime; // +0x3A7C
    int m_revengeIndex; // +0x3A80
    unsigned int m_driftOvertakes; // +0x3A84
    float m_lastWeaponTime; // +0x3A88
    int m_lastWeaponId; // +0x3A8C
    int m_hitHumanPlayer; // +0x3A90  Guessed: the name.
    int m_firstFinishAwarded; // +0x3A94
};
