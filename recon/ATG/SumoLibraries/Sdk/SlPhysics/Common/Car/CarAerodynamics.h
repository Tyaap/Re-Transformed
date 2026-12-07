#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlCoreDataCurve.h"
#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"

class SlBody;
namespace SlSimdMath { class SlVector4; }

class CarAerodynamics
{
public:
    CarAerodynamics(SlBody &);
    virtual ~CarAerodynamics();
    void Reset();
    unsigned int GetApplyingFrontDownforce() const;
    unsigned int GetApplyingRearDownforce() const;
    // CarAerodynamics(::SlBody &);  // 0x004C4750
    // ~CarAerodynamics();  // 0x004C48A0
    // ~CarAerodynamics();  // 0x004C48E0
    void UpdateSetup(float);  // 0x004C49C0
    void GenerateDownforceCurve(SlCoreDataCurve&, const CarAerodynamicsDownforceSetup&, float);  // 0x004C4A80
    float CalculateDrag(float) const;  // 0x004C4BD0
    float CalculateDownforce() const;  // 0x004C4D40
    void CalcForces();  // 0x004C4DC0
    void ApplyForces();  // 0x004C5010

    CarAerodynamicsSetup * m_pSetup; // +0x10
    SlBody * m_pBody; // +0x14
    SlSimdMath::SlVector4 m_frontForce; // +0x20
    SlSimdMath::SlVector4 m_rearForce; // +0x30
    SlSimdMath::SlVector4 m_frontForcePosition; // +0x40
    SlSimdMath::SlVector4 m_rearForcePosition; // +0x50
    SlSimdMath::SlVector4 m_dragForce; // +0x60
    SlSimdMath::SlVector4 m_simpleDownforce; // +0x70
    float m_frontDownforce; // +0x80
    float m_rearDownforce; // +0x84
    float m_dragScale; // +0x88
    int m_useSimpleDownforce; // +0x8C
    float m_topSpeed; // +0x90
    float m_topSpeedMul; // +0x94
    float m_dragMul; // +0x98
    SlCoreDataCurve m_dragCurve; // +0x9C
    SlCoreDataCurve m_frontDownforceCurve; // +0xC4
    SlCoreDataCurve m_rearDownforceCurve; // +0xEC
};
