#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class Racer;
class WeaponLaunchProperties;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

class WeaponTargetAquisition
{
public:
    void Initialise(WeaponObject*, unsigned int);  // 0x007F4540
    int GetIsInBlockingDistance() const;  // 0x007F4630
    int IsBlockedForLockOn(Racer*, unsigned int&);  // 0x007F46A0
    float CalcDistanceToTarget(Racer*);  // 0x007F4710
    int HasBeenEvaded(Racer*);  // 0x007F47D0
    void AddIgnoreRacer(Racer*);  // 0x007F4800
    int ShouldIgnoreRacer(Racer*);  // 0x007F4840
    void ChangeLaunchGroupTargetting(Racer*, unsigned int);  // 0x007F4870
    void SetIgnoreRacers(WeaponLaunchProperties*);  // 0x007F4940 [scored]
    WeaponTargetAquisition();  // 0x007F49D0 [file-fp]
    void EvadeCurrentTarget(unsigned int, unsigned int);  // 0x007F49F0
    Racer * GetHomingTargetCar();  // 0x007F4A90
    void OnChangeTarget(Racer*);  // 0x007F4BE0
    void CheckAndNotifyTargetChange();  // 0x007F4C30
    void SearchForTarget();  // 0x007F4CB0
    void UpdateTargetValidity();  // 0x007F4CE0
    void Update(float);  // 0x007F4D70

    float m_searchTime; // +0x0
    float m_maxLockDistance; // +0x4
    float m_minLockDistance; // +0x8
    float m_blockingDistance; // +0xC
    WeaponObject * m_pWeapon; // +0x10
    int m_targetPending; // +0x14
    Racer * m_pPendingTarget; // +0x18
    Racer * m_pTarget; // +0x1C
    Racer * m_pIgnored[12]; // +0x20
    int m_lockCount; // +0x50
    int m_canRetarget; // +0x54
    float m_lockTime; // +0x58
    SlSimdMath::SlVector4 m_forward; // +0x60
    int m_forwardTargeting; // +0x70
    int m_evadedTarget; // +0x74
    Racer * m_pEvaded[12]; // +0x78
    int m_numEvaded; // +0xA8
    unsigned int m_distanceMode; // +0xAC
    int m_dropWhenPassed; // +0xB0
    float m_updateTimer; // +0xB4
    float m_updateInterval; // +0xB8
};
