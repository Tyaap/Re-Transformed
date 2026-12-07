#pragma once
#include "SlPhysics/Common/SlCollisionListener.h"

class ArenaObject;
class SlCollisionResultInfo;

class ArenaCollisionListener : public SlCollisionListener
{
public:
    virtual void OnAddResult(const SlCollisionResultInfo&) override; // 0x0088E880

    ArenaCollisionListener() {}

    ArenaObject * m_pObject; // +0x8
};
