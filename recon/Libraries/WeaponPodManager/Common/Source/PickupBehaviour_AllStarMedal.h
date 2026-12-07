#pragma once
#include "PickupBehaviour.h"

class Racer;
class WeaponPodInstanceNode;

class PickupBehaviour_AllStarMedal : public PickupBehaviour
{
public:
    virtual unsigned int GetHighlightParticleHash() override; // 0x00493050
    virtual void OnCollision(Racer&, unsigned int, unsigned int&, unsigned int&) override; // 0x00492F60
    virtual void OnCollect(Racer&, unsigned int, unsigned int, unsigned int) override; // 0x00492F80
    virtual void SetMagnetDone(Racer&) override; // 0x00493020
    virtual int IsMagnetic() const { return 1; } // 0x0052CCC0
    virtual char * GetIdleAnimName() const override; // 0x00492EA0
    virtual char * GetHitAnimName() const override; // 0x00492EB0

    explicit PickupBehaviour_AllStarMedal(WeaponPodInstanceNode *pod) : PickupBehaviour(pod) {}
};
