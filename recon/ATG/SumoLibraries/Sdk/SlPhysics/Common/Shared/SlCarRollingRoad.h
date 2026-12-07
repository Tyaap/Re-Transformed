#pragma once
#include "SlPhysics/Common/SlCoreDataCurve.h"

class CarPhysics;

class CarRollingRoad
{
public:
    virtual ~CarRollingRoad();
    CarRollingRoad(CarPhysics &);
    void DoRollingRoad();
    // CarRollingRoad(CarPhysics&);  // 0x004D8520
    // ~CarRollingRoad();  // 0x004D8620
    // ~CarRollingRoad();  // 0x004D8660
    void UpdateSetup();  // 0x004D8740 [scored]
    // DoRollingRoad();  // 0x004D88A0

    CarPhysics * m_pCar; // +0x4
    SlCoreDataCurve m_brakeDistanceCurve; // +0x8
    SlCoreDataCurve m_driveForceCurve; // +0x30
    SlCoreDataCurve m_forceLimitCurve; // +0x58
    char m_unknown80[0x4];
    SlCoreDataCurve m_curve84; // +0x84
    unsigned int m_calculated; // +0xAC
};
