#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"

class CarSuspensionSetup;
class CarWheel;
class CarWheelSetup;
class SlBody;
class SlCollisionWorld;
namespace SlSimdMath { class SlVector4; }

class CarSuspension
{
public:
    CarSuspension(SlBody &body) : m_pBody(&body), m_pSetup(0), m_pWheel(0), m_pRayGroup(0), m_rayIndex(0xFFFFFFFF), m_restCompression(0.0f) {}
    virtual ~CarSuspension();
    void UserCollisionDetectFullCompression(unsigned int, SlCollisionWorld &, unsigned int);
    static float GetExtensionAtForce(float, const CarSuspensionSetup &);
    // ~CarSuspension();  // 0x004D4680
    void OnCreate(CarWheel*, CarWheelSetup*, SlCollisionRayGroup&);  // 0x004D46F0
    void UpdateSetup(unsigned int);  // 0x004D4790
    void PreCalcExtension(unsigned int);  // 0x004D4820
    void PostCalcExtension(unsigned int, const SlCollisionRayCastResult*);  // 0x004D4940
    void CalculateContact(float);  // 0x004D5050
    void CalcForces();  // 0x004D5120
    void ApplyForces();  // 0x004D5280
    // UserCollisionDetectFullCompression(unsigned int, SlCollisionWorld&, unsigned int);  // 0x004D5340
    // GetExtensionAtForce(float, const CarSuspensionSetup&);  // 0x004D5800

    SlBody * m_pBody; // +0x10
    CarWheelSetup * m_pSetup; // +0x14
    CarWheel * m_pWheel; // +0x18
    SlCollisionRayGroup * m_pRayGroup; // +0x1C
    SlBody * m_pContactBody; // +0x20
    unsigned int m_surface; // +0x24
    unsigned int m_surfaceType; // +0x28
    unsigned int m_stickyMaterials; // +0x2C
    SlSimdMath::SlVector4 m_localForce; // +0x30
    SlSimdMath::SlVector4 m_contactNormal; // +0x40
    SlSimdMath::SlVector4 m_contactPoint; // +0x50
    SlSimdMath::SlVector4 m_localContact; // +0x60
    SlSimdMath::SlVector4 m_hardPoint; // +0x70
    SlSimdMath::SlVector4 m_down; // +0x80
    unsigned int m_rayIndex; // +0x90
    SlCollisionRayCastResult m_result; // +0xA0
    int m_hasTouched; // +0x120
    float m_extension; // +0x124
    float m_extensionSpeed; // +0x128
    float m_restCompression; // +0x12C
    float m_springForce; // +0x130
    float m_extraForce; // +0x134
    float m_dampingForce; // +0x138
    int m_fullCompressionContact; // +0x13C
    int m_fullExtensionContact; // +0x140
    float m_rayLength; // +0x144
    float m_minExtensionRatio; // +0x148
    float m_maxExtensionRatio; // +0x14C
    float m_rayStartToWheel; // +0x150
    float m_reach; // +0x154
    float m_groundGap; // +0x158
    int m_inContact; // +0x15C
};
