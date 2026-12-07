#pragma once
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"

namespace SlSimdMath { class SlVector4; }

class BoatBuoyancyTestCorners
{
public:
    BoatBuoyancyTestCorners();
    ~BoatBuoyancyTestCorners();
    float GetBottomDepth() const { return m_water.m_found != 0 ? m_water.m_depth : 0.0f; }
    float GetTopDepth() const { return m_water.m_found != 0 ? m_topDepth : 0.0f; }
    // BoatBuoyancyTestCorners();  // 0x004CF150
    // ~BoatBuoyancyTestCorners();  // 0x004CF200

    SlSimdMath::SlVector4 m_localPosition; // +0x0
    SlSimdMath::SlVector4 m_position; // +0x10
    float m_topDepth; // +0x20
    WaterSurfaceProperties m_water; // +0x30
};

class BoatBuoyancySetup;
class BoatPhysics;
class BoatPhysicsWaterTest;
namespace SlSimdMath { class SlSimdFloat; }

class BoatBuoyancy
{
public:
    ~BoatBuoyancy();
    void Reset();
    void UpdateSetup(BoatPhysicsWaterTest *, SlSimdMath::SlSimdFloat *, WaterSurfaceProperties **);
    void CollectWaterTests(SlSimdMath::SlVector4 *);
    void FindWaterIntersections();
    static float FindSubmergedRatioFromArea(float, float, float, float);
    void FindSubmergedVolume();
    void ApplyLongDragForces();
    float CalcDrag(float) const;
    void ApplyBuoyancyForces();
    void ApplyLateralDragForces();
    explicit BoatBuoyancy(BoatPhysics *boat) : m_pWaterTest(0), m_pBoat(boat) { Reset(); }
    // ~BoatBuoyancy();  // 0x004CF210
    // Reset();  // 0x004CF230
    // UpdateSetup(BoatPhysicsWaterTest*, SlSimdMath::SlSimdFloat*, WaterSurfaceProperties**);  // 0x004CF300
    // CollectWaterTests(SlSimdMath::SlVector4*);  // 0x004CF400
    // FindWaterIntersections();  // 0x004CF480
    // FindSubmergedRatioFromArea(float, float, float, float);  // 0x004CF7A0
    // FindSubmergedVolume();  // 0x004CF910
    // ApplyBuoyancyForces();  // 0x004CFC50
    // ApplyLongDragForces();  // 0x004D0710
    // CalcDrag(float) const;  // 0x004D08C0
    // ApplyLateralDragForces();  // 0x004D09C0
    float GetBoatDepthAtForce(float, float);  // 0x004D13B0

    BoatPhysicsWaterTest * m_pWaterTest; // +0x0
    BoatPhysics * m_pBoat; // +0x4
    const BoatBuoyancySetup * m_pSetup; // +0x8
    BoatBuoyancyTestCorners m_corners[4]; // +0x10
    SlSimdMath::SlVector4 m_lateralForces[2]; // +0x390
    SlSimdMath::SlVector4 m_lateralPositions[2]; // +0x3B0
    SlSimdMath::SlVector4 m_lateralForce; // +0x3D0
    SlSimdMath::SlVector4 m_longForce; // +0x3E0
    SlSimdMath::SlVector4 m_longPosition; // +0x3F0
    SlSimdMath::SlVector4 m_flowAlong; // +0x400
    SlSimdMath::SlVector4 m_flowAcross; // +0x410
    float m_buoyancyMul; // +0x420
    float m_slowBuoyancyMul; // +0x424
    float m_cornerDragMul; // +0x428
    float m_cornerDragSpeedMul; // +0x42C
    float m_density; // +0x430
    float m_depth; // +0x434
    float m_submergedVolume; // +0x438
    float m_submergedRatio; // +0x43C
    float m_volume; // +0x440
    float m_submergedFront; // +0x444
    float m_submergedBack; // +0x448
    float m_submergedRight; // +0x44C
    float m_submergedLeft; // +0x450
    float m_submergedTop; // +0x454
    float m_submergedBottom; // +0x458
    float m_antiPitch; // +0x45C
    float m_dragScale; // +0x460
    unsigned int m_applyDrag; // +0x464
};
