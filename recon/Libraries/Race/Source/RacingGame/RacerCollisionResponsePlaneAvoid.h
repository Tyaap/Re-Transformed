#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class SlBody;

class RacerCollisionResponsePlaneAvoid : public SlCollisionListener
{
public:
    virtual ~RacerCollisionResponsePlaneAvoid(); // 0x008D4B40
    virtual void OnAddPoint(SlCollisionPoint*) override; // 0x008D4760

    void Update(float, SlBody *);  // 0x008D3FC0

    void Reset();  // 0x008D3ED0
    // ~RacerCollisionResponsePlaneAvoid();  // 0x008D3F00
    // Update(float, SlBody*);  // 0x008D3FC0
    RacerCollisionResponsePlaneAvoid();  // 0x008D48B0

    unsigned int m_listenerPad[2]; // +0x8
    SlCollisionRay m_ray; // +0x10
    SlCollisionRayCastResult m_rayResults[5]; // +0x260
    SlCollisionPhantom m_phantom; // +0x4E0
    SlCollShapeSphere * m_pSphere; // +0x640
    SlBody * m_pBody; // +0x644
    float m_avoidSteer; // +0x648
    float m_avoidPitch; // +0x64C
    float m_cooldown; // +0x650
    unsigned int m_materialMask; // +0x654
    int m_avoiding; // +0x658
    float m_steerInput; // +0x65C
    float m_pitchInput; // +0x660
};
