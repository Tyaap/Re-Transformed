#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCameraInfoClass.h"

class SlCameraComponentCollisionInstance;
class SlCameraSubject;
class SlPhysicsManager;
class SlXMLAttribute;

// No vtable of its own (abstract);
// its virtual function count is unknown.
class SlCameraBase
{
public:
    virtual ~SlCameraBase();
    virtual void AddCollisionToWorld(SlPhysicsManager*, unsigned int, unsigned int, unsigned int, unsigned int);
    virtual void Serialise(SlXMLAttribute*, unsigned int) {}
    virtual void OnUpdate(float) = 0;

    SlCameraBase(const char*);  // 0x004BE630 [callgraph3]
    // ~SlCameraBase();  // 0x004BE6A0 [scored]
    void Update(float);  // 0x004BE6B0
    void SetSubject(SlCameraSubject*, bool);  // 0x004BE6E0 [callgraph3]
    // ~SlCameraBase();  // 0x004C0A20

    SlCameraInfo m_info; // +0x10
    char m_name[32]; // +0x50
    SlCameraSubject * m_pSubject; // +0x70
    unsigned int m_subjectChanged; // +0x74
    SlCameraComponentCollisionInstance * m_pCollision; // +0x78
};
