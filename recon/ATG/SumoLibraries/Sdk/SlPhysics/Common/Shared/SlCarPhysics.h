#pragma once
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SlPhysics/Common/Car/SlCarSuspension.h"
#include "SlPhysics/Common/Car/CarTyreModel.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/SlCarControls.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Car/CarAerodynamics.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Shared/CarPowerslide.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "SlPhysics/Common/Shared/CarWeightTransfer.h"
#include "SlPhysics/Common/Shared/SlCarDamage.h"
#include "SlPhysics/Common/Shared/SlCarRollingRoad.h"
#include "SlPhysics/Common/Car/SlCarNitro.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlSlowDown.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Car/SlCarInAir.h"

class CarPhysicsParts
{
public:
    explicit CarPhysicsParts(CarPhysics *car);
    // CarPhysicsParts(CarPhysics*);  // 0x004AF110
    ~CarPhysicsParts();  // 0x004AF680

    CarWheel m_wheel0; // +0x0
    CarWheel m_wheel1; // +0x1E0
    CarWheel m_wheel2; // +0x3C0
    CarWheel m_wheel3; // +0x5A0
    CarSuspension m_suspension0; // +0x780
    CarSuspension m_suspension1; // +0x8E0
    CarSuspension m_suspension2; // +0xA40
    CarSuspension m_suspension3; // +0xBA0
    CarTyreModel m_tyreModel0; // +0xD00
    CarTyreModel m_tyreModel1; // +0xD3C
    CarDriveLine m_driveLine; // +0xD78
    CarControls m_controls; // +0xDC4
    CarAerodynamics m_aerodynamics; // +0xE30
    CarSetup m_setup; // +0xF50
    CarPowerslide m_powerslide; // +0x1690
    CarArcadeDrift m_arcadeDrift; // +0x16F0
    CarWeightTransfer m_weightTransfer; // +0x17A0
    CarDamage m_damage; // +0x1810
    CarRollingRoad m_rollingRoad; // +0x1868
    CarNitro m_nitro; // +0x1918
    SlowDown m_slowDown; // +0x1924
    CarInAir m_inAir; // +0x1950
};
void CarPhysics_AddUserContactPoint(SlCollisionObject* object, SlCollisionPointContact* contact, SlCollisionResult* result, void* tag, unsigned int surface);
