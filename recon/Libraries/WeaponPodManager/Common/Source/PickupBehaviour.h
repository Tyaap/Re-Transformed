#pragma once
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"

class Racer;
class WeaponPodInstanceNode;

class PickupBehaviour
{
public:
    virtual ~PickupBehaviour() {} // 0x00492F20
    virtual unsigned int GetHighlightParticleHash() = 0;
    virtual void OnCollision(Racer&, unsigned int, unsigned int&, unsigned int&) = 0;
    virtual void OnCollect(Racer&, unsigned int, unsigned int, unsigned int) = 0;
    virtual void SetMagnetDone(Racer&) = 0;
    virtual int IsMagnetic() const = 0;
    virtual char * GetIdleAnimName() const = 0;
    virtual char * GetHitAnimName() const = 0;

    explicit PickupBehaviour(WeaponPodInstanceNode *pod) : m_pPod(pod) {}

    void TriggerPickupEffect(Racer&, GenHashTable_GameEffectHashes);  // 0x004930E0 [callgraph2]

    WeaponPodInstanceNode * m_pPod; // +0x4
};
