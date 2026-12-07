#pragma once
#include "RacerCollisionResponseSlideWall.h"
#include "RacerCollisionResponseVehicleVehicle.h"
#include "RacerCollisionResponseBoatAvoid.h"
#include "Libraries/Race/Source/RacerCollisionResponseBase.h"

class Racer;
class SlBody;
class SlBodyTimeStep;

class RacerCollisionResponseBoat : public RacerCollisionResponseBase
{
public:
    virtual ~RacerCollisionResponseBoat(); // 0x008A5A50
    virtual void Reset() override; // 0x008A5A10
    virtual void Update(float, SlBody*) override; // 0x008A5B00
    virtual void Process(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) override; // 0x008A5FB0
    virtual void OnPostSolve(SlCollisionResult*, SlBody*, const SlBodyTimeStep&) override; // 0x008A5B50
    virtual int GetType() const override; // 0x00593390

    RacerCollisionResponseBoat(Racer*);  // 0x008A5980 [fp-callees]
    void LimitJumpReaction(SlCollisionPoint*, SlBody*, const SlBodyTimeStep&);  // 0x008A5D00

    RacerCollisionResponseSlideWall m_slideWall; // +0x10
    RacerCollisionResponseVehicleVehicle m_vehicleVehicle; // +0x1E0
    RacerCollisionResponseBoatAvoid m_avoid; // +0x1F0
    unsigned int m_jumpMaterial; // +0x850
};
