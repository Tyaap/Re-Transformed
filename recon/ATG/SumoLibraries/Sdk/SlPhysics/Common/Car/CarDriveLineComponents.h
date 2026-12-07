#pragma once
#include "CarEngine.h"
#include "CarGearbox.h"
#include "CarDifferential.h"
#include "CarDriveDifferential.h"

class CarDriveLineComponents
{
public:
    CarDriveLineComponents();
    // CarDriveLineComponents();  // 0x004D5AF0

    CarEngine m_engine; // +0x0
    CarGearbox m_gearbox; // +0x4C
    CarDifferential m_frontDifferential; // +0xE8
    CarDifferential m_rearDifferential; // +0x120
    CarDriveDifferential m_centreDifferential; // +0x158
};
