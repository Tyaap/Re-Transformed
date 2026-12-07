#pragma once
#include "PickupBehaviour.h"

class Racer;
class WeaponPodInstanceNode;

class PickupBehaviour_WeaponPod : public PickupBehaviour
{
public:
    virtual unsigned int GetHighlightParticleHash() override; // 0x00492E70
    virtual void OnCollision(Racer&, unsigned int, unsigned int&, unsigned int&) override; // 0x004929D0
    virtual void OnCollect(Racer&, unsigned int, unsigned int, unsigned int) override; // 0x00492D00
    virtual void SetMagnetDone(Racer&) override; // 0x00492E40
    virtual int IsMagnetic() const { return 1; } // 0x0052CCC0
    virtual char * GetIdleAnimName() const override; // 0x004929B0
    virtual char * GetHitAnimName() const override; // 0x004929C0

    explicit PickupBehaviour_WeaponPod(WeaponPodInstanceNode *pod) : PickupBehaviour(pod) {}
};
