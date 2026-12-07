#pragma once
#include "SlPhysics/Common/Boat/SlBoatControls.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Boat/SlBoatNitro.h"
#include "BoatDrift.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlSlowDown.h"

class BoatPhysics;

class BoatPhysicsParts
{
public:
    explicit BoatPhysicsParts(BoatPhysics *boat);

    BoatControls m_controls; // +0x0
    BoatBuoyancy m_buoyancy; // +0x60
    BoatSetup m_setup; // +0x4D0
    BoatOutboardMotor m_motor; // +0x900
    BoatInAir m_inAir; // +0xB20
    BoatNitro m_nitro; // +0xBA0
    BoatDrift m_drift; // +0xBB0
    SlowDown m_slowDown; // +0xC90
};
