// The boat's water test. Update scales the small waves down as the boat slides
// (none at the setup's slide angle) and up with its speed (full at the setup's speed). The water
// query asks the setup's batch callback for the water at each point; unless the water's flags keep
// its flow, the flow across is faded out by 20 mph (only across the boat's forward axis with the
// "Flow Forwards Only" debug toggle); each water point gets its viscosity level from its flags.
//
// Calling conventions: whole-program optimisation passes the test (and the radii) in registers;
// written as ordinary members (differs by design).
#include "SlMemory/Common/SlMemory.h"
#include "BoatDrag.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "BoatSetup.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

using namespace SlSimdMath;

// BoatPhysicsDebugToggles, "Flow Forwards Only" (never set in the PC build)
unsigned int g_BoatFlowForwardsOnly;                             // 0x00EC2024

namespace
{
	const float kFlowFadeMph = 20.0f;
}

// the drag of a speed: the speed times the density and the coefficient
float GetDragForceV(float speed, float density, float coefficient)
{
	return speed * density * coefficient;
}

// the drag of a speed squared, against the speed's direction's sign
float GetDragForceVSquared(float speed, float density, float coefficient)
{
	const float sign = speed < 0.0f ? -1.0f : 1.0f;
	return sign * speed * speed * density * coefficient;
}

void BoatPhysicsWaterTest::Update(float)
{
	const float speed = m_pBoat->m_speed;
	const BoatWaterTestSetup* const setup = m_pSetup;
	if (setup->m_mFSlideAngleForNoWaves == 0.0f)
	{
		m_waveScale = 0.0f;
	}
	else
	{
		const float slide = fabsf(m_slideAngle) / setup->m_mFSlideAngleForNoWaves;
		m_waveScale = 1.0f - (slide < 0.0f ? 0.0f : (1.0f < slide ? 1.0f : slide));
	}
	if (!(setup->m_mFSpeedForMaxEffect > 0.0f))
	{
		return;
	}
	const float effect = speed / (setup->m_mFSpeedForMaxEffect * kMphToMetresPerSecond);
	m_waveScale = (effect < 0.0f ? 0.0f : (effect > 1.0f ? 1.0f : effect)) * m_waveScale;
}

void BoatPhysicsWaterTest::GetWaterProperties(const SlSimdMath::SlVector4* positions, const SlSimdMath::SlSimdFloat* radii, WaterSurfaceProperties** results, unsigned int count)
{
	m_pSetup->m_pGetWaterPropertiesBatch(positions, radii, results, count);
	for (unsigned int i = 0; i < count; ++i)
	{
		WaterSurfaceProperties* const water = results[i];
		const BoatPhysics* const boat = m_pBoat;
		if ((water->m_flags & boat->m_pSetup->m_general.m_keepFlowFlags) == 0)
		{
			const float mph = static_cast<float>(boat->m_speed * static_cast<double>(kMetresPerSecondToMph));
			const float keep = 1.0f - SlUnitRatio(mph, 0.0f, kFlowFadeMph);
			if (g_BoatFlowForwardsOnly == 0)
			{
				(SlVec::Splat(keep) * SlVec(water->m_flowAcross)).Store(water->m_flowAcross);
			}
			else
			{
				const SlVec normal(water->m_normal);
				const SlVec ahead(boat->m_shapeTransform.row[2]);
				const SlVec forward = Normalise3(ahead - Dot3Splat(normal, ahead) * normal);
				const SlVec flow(water->m_flowAcross);
				const SlVec across = flow - Dot3Splat(flow, forward) * forward;
				(SlVec(water->m_flowAcross) - across).Store(water->m_flowAcross);
				(SlVec::Splat(keep) * across + SlVec(water->m_flowAcross)).Store(water->m_flowAcross);
				(SlVec(water->m_flowAlong) + SlVec(water->m_flowAcross)).Store(water->m_flow);
			}
		}
		water->m_pBoatModifiers = &m_pBoat->m_pSetup->m_waterTest.m_viscosity[0];
		const BoatWaterTestSetup& setup = m_pBoat->m_pSetup->m_waterTest;
		const unsigned int flags = water->m_flags;
		const unsigned int first = setup.m_viscosityFlags1 & flags;
		if (first != 0 && (setup.m_viscosityFlags2 & flags) != 0)
		{
			water->m_pBoatModifiers = &setup.m_viscosity[3];
		}
		else if (first == 0 && (setup.m_viscosityFlags2 & flags) != 0)
		{
			water->m_pBoatModifiers = &setup.m_viscosity[2];
		}
		else if (first != 0)
		{
			water->m_pBoatModifiers = &setup.m_viscosity[1];
		}
	}
}
