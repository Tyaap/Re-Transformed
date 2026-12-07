#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class BoatPhysics;
class SlBody;

class RacerCollisionResponseBoatAvoid : public SlCollisionListener
{
public:
    virtual ~RacerCollisionResponseBoatAvoid(); // 0x008D8F80
    virtual void OnAddPoint(SlCollisionPoint*) override; // 0x008D8BC0

    void Reset();  // 0x008D8680
    // ~RacerCollisionResponseBoatAvoid();  // 0x008D86A0
    void Update(float, BoatPhysics*);  // 0x008D8760 [scored]
    RacerCollisionResponseBoatAvoid();  // 0x008D8D10

    unsigned int m_listenerPad[2]; // +0x8
    SlCollisionRay m_ray; // +0x10
    SlCollisionRayCastResult m_rayResults[5]; // +0x260
    SlCollisionPhantom m_phantom; // +0x4E0
    SlCollShapeSphere * m_pSphere; // +0x640
    SlBody * m_pBody; // +0x644
    float m_avoidSteer; // +0x648
    float m_cooldown; // +0x64C
    float m_steerInput; // +0x650
};
