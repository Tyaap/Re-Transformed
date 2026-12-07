#pragma once
#include "RacerCollisionResponseSlideWall.h"
#include "RacerCollisionResponseVehicleVehicle.h"
#include "Libraries/Race/Source/RacerCollisionResponseBase.h"

class CarPhysics;
class Racer;
class SlBody;
class SlBodyTimeStep;
class SlCollisionResult;

class RacerCollisionResponseCar : public RacerCollisionResponseBase
{
public:
    virtual ~RacerCollisionResponseCar(); // 0x008A6220
    virtual void Reset() override; // 0x008A6190
    virtual void Update(float, SlBody*) override; // 0x008A6F80
    virtual void Process(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) override; // 0x008A6400
    virtual void OnPostSolve(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) override; // 0x008A62C0
    virtual int GetType() const { return 0; } // 0x0045FC10

    RacerCollisionResponseCar(Racer*);  // 0x008A6110 [callers2]
    void UpdateInWater(CarPhysics*, float);  // 0x008A6A30

    RacerCollisionResponseSlideWall m_slideWall; // +0x10
    RacerCollisionResponseVehicleVehicle m_vehicleVehicle; // +0x1E0
    float m_timeInWater; // +0x1E4
    float m_timeSinceWallHit; // +0x1E8
    float m_runningTime; // +0x1EC
    int m_justLanded; // +0x1F0
    float m_timeAirborne; // +0x1F4
    float m_timeGrounded; // +0x1F8
    int m_resetAirTime; // +0x1FC
};
