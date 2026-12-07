#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class Racer;
class RacerCollisionResponseBase;
class RacerCollisionResponseBoat;
class RacerCollisionResponsePlane;
class SlBody;
class SlBodyTimeStep;
class eCollisionDirn;
class eCollisionSeverity;
namespace SlSimdMath { class SlVector4; }

class RacerCollisionListener : public SlCollisionListener
{
public:
    // The side a shunt hit, in m_shuntDirection (the names: the shunt animation RacerAnimation asks for).
    enum
    {
        kShunt_None = 0,
        kShunt_Front = 1,
        kShunt_Left = 2,
        kShunt_Right = 3,
        kShunt_Back = 4
    };

    // Guessed: the names. m_vehicleHit, the strongest hit's kind: none, another vehicle, the track or a wall,
    // anything else.
    enum
    {
        kHit_None = 0,
        kHit_Vehicle = 1,
        kHit_Surface = 2,
        kHit_Other = 3
    };

    virtual ~RacerCollisionListener(); // 0x007C43C0
    virtual void OnAddPoint(SlCollisionPoint*) override; // 0x007C4110
    virtual void OnPreSolveSetup(SlCollisionResult*, const SlBodyTimeStep&) override; // 0x007C4460
    virtual void OnPostSolve(SlCollisionResult*, const SlBodyTimeStep&) override; // 0x007C4080
    virtual void OnPreIntegrate(float); // 0x007C3FE0
    virtual void Reset(unsigned int); // 0x007C3F20

    static unsigned int RemoveIgnoredFlags(unsigned int);  // 0x007C3EB0
    static unsigned int GetVehicleInterestedCollisionMaterials(Racer*);  // 0x007C3ED0 [callgraph2]
    RacerCollisionResponsePlane * GetPlaneResponse();  // 0x007C40B0
    RacerCollisionResponseBoat * GetBoatResponse();  // 0x007C40E0
    void UpdateVehicleToVehicleCollisionGameplay(SlCollisionPoint*, ::eCollisionSeverity&, ::eCollisionDirn&);  // 0x007C4190 [fp-callees]
    RacerCollisionListener(SlBody&, int, Racer*);  // 0x007C4260 [callers2]

    SlSimdMath::SlVector4 m_normals[8]; // +0x10
    unsigned int m_numNormals; // +0x90
    SlBody * m_pBody; // +0x94
    unsigned int m_vehicleHit; // +0x98
    int m_inContact; // +0x9C
    unsigned int m_hitMaterials; // +0xA0
    unsigned int m_previousHitMaterials; // +0xA4
    unsigned int m_hitSurface; // +0xA8
    float m_impactAngle; // +0xAC
    unsigned int m_shuntDirection; // +0xB0
    unsigned int m_shuntSeverity; // +0xB4
    float m_sinceContact; // +0xB8
    float m_contactTime; // +0xBC
    unsigned int m_numContacts; // +0xC0
    SlCollisionPoint m_lastPoint; // +0xD0
    float m_impactSpeed; // +0x1F0
    float m_impactBodySpeed; // +0x1F4
    int m_vehicleKind; // +0x1F8
    char m_respotOnHardHit; // +0x1FC
    unsigned int m_unknown200; // +0x200
    unsigned int m_sustainedContact; // +0x204  Guessed: the name.
    RacerCollisionResponseBase * m_pResponse; // +0x208
};
