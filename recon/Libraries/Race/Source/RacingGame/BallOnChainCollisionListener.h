#pragma once
#include "SlPhysics/Common/SlCollisionListener.h"

class Racer;
class SlBodyTimeStep;
class SlCollisionResult;

class BallOnChainCollisionListener : public SlCollisionListener
{
public:
    virtual void OnPreSolveSetup(SlCollisionResult*, const SlBodyTimeStep&) override; // 0x008A1310

    explicit BallOnChainCollisionListener(Racer *racer) : m_pRacer(racer) {}   // inline in the BallOnChain constructor (0x008A2E20)

    Racer * m_pRacer; // +0x8
};
