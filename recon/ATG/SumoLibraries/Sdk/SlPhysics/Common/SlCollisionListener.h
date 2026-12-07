#pragma once
#include "SlBaseClass.h"

class SlBodyTimeStep;
class SlCollisionPoint;
class SlCollisionResult;
class SlCollisionResultInfo;

class SlCollisionListener : public SlBaseClass
{
public:
    virtual void OnAddResult(const SlCollisionResultInfo&) {} // 0x0068CB30
    virtual void OnAddPoint(SlCollisionPoint*) {} // 0x0068CB30
    virtual void OnPreSolveSetup(SlCollisionResult*, const SlBodyTimeStep&) {} // 0x0079C370
    virtual void OnPostSolve(SlCollisionResult*, const SlBodyTimeStep&) {} // 0x0079C370

    SlCollisionListener() : m_unknown4(0) {}

    unsigned int m_unknown4; // +0x4
};
