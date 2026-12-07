#pragma once
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponseSlideWall.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponseVehicleVehicle.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneAvoid.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneHover.h"
#include "RacerCollisionResponseBase.h"

class Racer;
class SlBody;
class SlBodyTimeStep;

class RacerCollisionResponsePlane : public RacerCollisionResponseBase
{
public:
    virtual ~RacerCollisionResponsePlane(); // 0x008A5610
    virtual void Reset() override; // 0x008A55D0
    virtual void Update(float, SlBody*) override; // 0x008A5650
    virtual void Process(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) override; // 0x008A58C0
    virtual void OnPostSolve(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) override; // 0x008A56E0
    virtual int GetType() const { return 1; } // 0x0052CCC0

    RacerCollisionResponsePlane(Racer*);  // 0x008A54A0 [callers2]
    // ~RacerCollisionResponsePlane();  // 0x008A5540

    RacerCollisionResponseSlideWall m_slideWall; // +0x10
    RacerCollisionResponseVehicleVehicle m_vehicleVehicle; // +0x1E0
    RacerCollisionResponsePlaneAvoid m_avoid; // +0x1F0
    RacerCollisionResponsePlaneHover m_hover; // +0x860
};
