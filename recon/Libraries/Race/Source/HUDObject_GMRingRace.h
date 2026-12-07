#pragma once
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMRingRace : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00714540
    virtual void Update(float) override; // 0x007168C0
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    HUDObject_GMRingRace(unsigned int);  // 0x00714550
    void SetLives(int, int);  // 0x00714590 [const]
};
}
