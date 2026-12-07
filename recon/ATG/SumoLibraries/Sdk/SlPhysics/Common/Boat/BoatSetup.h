#pragma once

#include "BoatControlsSetup.h"
#include "BoatBuoyancySetup.h"

#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"

class SlXMLAttribute;

class BoatSetup
{
public:
    ~BoatSetup();  // 0x004ACC70
    BoatSetup();  // 0x004B9C30
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BC6A0

    BoatGeneralSetup m_general; // +0x0
    BoatControlsSetup m_controls; // +0x90
    BoatBuoyancySetup m_buoyancy; // +0x140
    BoatOutboardMotorSetup m_outboardMotor; // +0x210
    BoatInAirSetup m_inAir; // +0x2A0
    BoatNitroSetup m_nitro; // +0x2EC
    BoatDriftSetup m_drift; // +0x300
    BoatPokeSetup m_poke; // +0x370
    BoatWaterTestSetup m_waterTest; // +0x3C4
};
