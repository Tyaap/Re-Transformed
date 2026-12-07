#pragma once
// The classes of  and the data it defines for other files.

extern unsigned int g_SlPhysics_MaxBodies;                            // 0x00BC1B40
extern unsigned int g_SlCollisionWorld_maxPairs;                      // 0x00BC1B48

class SlBody;

class SlPhysicsListener
{
public:
    virtual ~SlPhysicsListener() {} // 0x006F5E40
    virtual void OnAddRigidBody(SlBody*) {} // 0x0068CB30
    virtual void OnRemoveRigidBody(SlBody*) {} // 0x0068CB30
    virtual void OnPreIntegrate(float) {} // 0x0068CB30
    virtual void OnPostIntegrate(float) {} // 0x0068CB30
    virtual void OnPostUpdate() {} // 0x0075B850
    virtual void OnPreUpdate() {} // 0x0075B850
};
