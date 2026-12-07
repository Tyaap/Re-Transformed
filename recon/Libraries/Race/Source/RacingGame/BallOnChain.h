#pragma once
#include "BallOnChainCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class Racer;
class SeInstanceTransformNode;
class SlBody;
class SlConstraintBallSocket;
class VehicleModel;
namespace SlSimdMath { class SlVector4; }

class BallOnChain
{
public:
    virtual ~BallOnChain(); // 0x008A13A0

    void AddToWorld();  // 0x008A0A00
    void RemoveFromWorld();  // 0x008A0A80
    void ApplySphereDrag();  // 0x008A0B00
    // ~BallOnChain();  // 0x008A0C00
    void UpdateSystemSetup();  // 0x008A0CF0
    void Reset();  // 0x008A1110 [scored]
    void SetEnabled(unsigned int);  // 0x008A13E0 [file-fp]
    void Update(float);  // 0x008A14E0
    void CreatePhysicsConstraints(SeInstanceTransformNode*, unsigned int);  // 0x008A2610
    BallOnChain(VehicleModel*, Racer*, SeInstanceTransformNode*, int);  // 0x008A2E20

    VehicleModel * m_pVehicleModel; // +0x10
    Racer * m_pRacer; // +0x14
    SeInstanceTransformNode * m_pLinkNodes[5]; // +0x18
    SlSimdMath::SlMatrix4 m_linkTransforms[5]; // +0x30
    SlConstraintBallSocket * m_pConstraints[5]; // +0x170
    BallOnChainCollisionListener m_collisionListener; // +0x184
    unsigned int m_numLinks; // +0x190
    SlBody * m_pLinks[4]; // +0x194
    SlBody * m_pBall; // +0x1A4
    SlSimdMath::SlVector4 m_anchorVelocity; // +0x1B0
    SlSimdMath::SlVector4 m_anchorPosition; // +0x1C0
    SlSimdMath::SlVector4 m_firstLinkPivot; // +0x1D0
    SlSimdMath::SlVector4 m_ballPivotOffset; // +0x1E0
    float m_blend; // +0x1F0
    float m_blendTarget; // +0x1F4
};
