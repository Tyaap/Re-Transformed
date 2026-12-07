#pragma once
// Hand-written. The per-vehicle physics override blocks of RacerSetupOverrides, serialised from the racer XML
// by GameDatabase::SetupRacerData (class names descriptive; member names from the XML attributes).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }
class SlXMLAttribute;

// the car block of RacerSetupOverrides (+0x10 .. +0x60)
class RacerCarPhysicsOverride
{
public:
	void Serialise(SlXMLAttribute* parent, unsigned int flags);

	float m_gfxCamberFront;                         // +0x0
	float m_gfxCamberRear;                          // +0x4
	float m_gfxExtraMoveInYFront;                   // +0x8
	float m_gfxExtraMoveInYRear;                    // +0xC
	float m_gfxMaxSuspExtDeltaFront;                // +0x10
	float m_gfxMaxSuspExtDeltaRear;                 // +0x14
	float m_gfxRadiusFront;                         // +0x18
	float m_gfxSkidmarkWidthFront;                  // +0x1C
	float m_gfxSkidmarkWidthRear;                   // +0x20
	float m_gfxRadiusRear;                          // +0x24
	float m_suspHeightOffset;                       // +0x28
	float m_unknown2C;                               // +0x2C
	SlSimdMath::SlVector4 m_collisionMin;         // +0x30
	SlSimdMath::SlVector4 m_collisionMax;         // +0x40
};

// the boat block (+0x60 .. +0x90)
class RacerBoatPhysicsOverride
{
public:
	void Serialise(SlXMLAttribute* parent, unsigned int flags);

	SlSimdMath::SlVector4 m_collisionMin;         // +0x0
	SlSimdMath::SlVector4 m_collisionMax;         // +0x10
	float m_buoyancyOffset;                         // +0x20
	float m_antiRollDelta;                          // +0x24
	float m_antiPitchDelta;                         // +0x28
	float m_smallWaveMul;                           // +0x2C
};

// the plane blocks (+0x90 and the All-Star plane at +0xE0, 0x50 bytes each)
class RacerPlanePhysicsOverride
{
public:
	void Serialise(SlXMLAttribute* parent, unsigned int flags);

	unsigned int m_useOverrides;                    // +0x0
	SlSimdMath::SlVector4 m_collisionBodyMin;     // +0x10
	SlSimdMath::SlVector4 m_collisionBodyMax;     // +0x20
	SlSimdMath::SlVector4 m_collisionWingMin;     // +0x30
	SlSimdMath::SlVector4 m_collisionWingMax;     // +0x40
};
