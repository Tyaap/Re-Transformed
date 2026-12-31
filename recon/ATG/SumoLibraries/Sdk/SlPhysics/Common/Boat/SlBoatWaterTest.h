#pragma once
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"

class BoatPhysics;
class BoatViscositySetup;
class BoatWaterTestSetup;
struct WaterSurfaceProperties;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

class BoatPhysicsWaterTest
{
public:
	void Update(float);  // 0x004D27C0
	void GetWaterProperties(const SlSimdMath::SlVector4* positions, const SlSimdMath::SlSimdFloat* radii, WaterSurfaceProperties** results, unsigned int count);  // 0x004D2890
	explicit BoatPhysicsWaterTest(BoatPhysics* boat) : m_pBoat(boat), m_pSetup(0) {}

	BoatPhysics* m_pBoat; // +0x0
	const BoatWaterTestSetup* m_pSetup; // +0x4
	float m_slideAngle; // +0x8
	float m_waveScale; // +0xC
};

struct WaterSurfacePropertiesBase
{
public:
	virtual ~WaterSurfacePropertiesBase() {} // 0x004A9580
	virtual void Reset()  // 0x004A9540
	{
		m_flow.X() = 0.0f;
		m_flow.Y() = 0.0f;
		m_flow.Z() = 0.0f;
		m_flow.W() = 0.0f;
		m_surface.X() = 0.0f;
		m_surface.Y() = 0.0f;
		m_surface.Z() = 0.0f;
		m_surface.W() = 0.0f;
		m_surfaceNormal = g_SlVector4_YAxis;
		m_density = 1000.0f;
		m_normal.X() = 0.0f;
		m_normal.Y() = 1.0f;
		m_normal.Z() = 0.0f;
		m_normal.W() = 0.0f;
		m_flags = 0;
		m_surfaceType = 0;
		m_found = 0;
	}

	explicit WaterSurfacePropertiesBase(unsigned int noFlow) : m_pSample(0), m_noFlow(noFlow) { Reset(); }

	SlSimdMath::SlVector4 m_surface; // +0x10
	SlSimdMath::SlVector4 m_flow; // +0x20
	SlSimdMath::SlVector4 m_surfaceNormal; // +0x30
	SlSimdMath::SlVector4 m_normal; // +0x40
	struct WaterSurfaceSample* m_pSample; // +0x50
	float m_density; // +0x54
	// m_flags. Guessed: the names.
	enum
	{
		kWaterFlag_HasNormal = 0x2,
		kWaterFlag_KeepFlow = 0x100,
		kWaterFlag_Viscosity1 = 0x20000,
		kWaterFlag_Viscosity2 = 0x40000,
		kWaterFlag_NoHover = 0x100000  // planes do not hover over it
	};

	unsigned int m_flags; // +0x58
	unsigned int m_surfaceType; // +0x5C
	int m_found; // +0x60
	unsigned int m_noFlow; // +0x64
};

struct WaterSurfaceProperties : public WaterSurfacePropertiesBase
{
public:
	virtual void Reset() override; // 0x004A9610

	void ResetOwn()  // 0x004A9680
	{
		SlSimdMath::SlVec::Zero().Store(m_flowAcross);
		SlSimdMath::SlVec::Zero().Store(m_flowAlong);
		m_depth = 0.0f;
		m_usedNormal = g_SlVector4_YAxis;
		m_pBoatModifiers = 0;
	}
	WaterSurfaceProperties(unsigned int noFlow) : WaterSurfacePropertiesBase(noFlow) { ResetOwn(); }  // 0x004A95C0
	WaterSurfaceProperties& operator=(const WaterSurfaceProperties& other);

	SlSimdMath::SlVector4 m_usedNormal; // +0x70
	SlSimdMath::SlVector4 m_flowAcross; // +0x80
	SlSimdMath::SlVector4 m_flowAlong; // +0x90
	float m_depth; // +0xA0
	const BoatViscositySetup* m_pBoatModifiers; // +0xA4
};
