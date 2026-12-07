// The boat floats on the box of its setup's buoyancy shape. Its four bottom corners are tested
// against the water (the boat's water test gets their positions, radii and properties). A corner in
// the water has its bottom depth (the water's) and its top depth (the top of the box above it, along
// the boat's up axis), and its surface point is moved to where the up axis through the corner meets
// the water (at most the box's height up). The corners in the water give the average flows, depth and
// density, and the corners whose water has boat modifiers give their average. From the eight depths
// come the part of the box under water (its volume) and of each face.
//
// Calling conventions: whole-program optimisation passes the buoyancy (or the positions) in a
// register; written as ordinary members (differs by design).
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "BoatBuoyancySetup.h"

#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "BoatDrag.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

using namespace SlSimdMath;

float g_SlSharedFloat_0_75 = 0.75f;                          // 0x00BC3408 (0.75)

namespace
{
	const unsigned int kNumCorners = 4;
	const float kWaterTestRadius = 10.0f;
}

BoatBuoyancyTestCorners::BoatBuoyancyTestCorners()
	: m_water(0)
{
	const SlVec zero = SlVec::Zero();
	zero.Store(m_localPosition);
	m_water.Reset();
	m_topDepth = 0.0f;
	zero.Store(m_position);
}

BoatBuoyancyTestCorners::~BoatBuoyancyTestCorners()
{
}

BoatBuoyancy::~BoatBuoyancy()
{
}

void BoatBuoyancy::Reset()
{
	const SlSimdMath::SlVec zero(_mm_setzero_ps());
	m_density = 0.0f;
	m_depth = 0.0f;
	m_submergedVolume = 0.0f;
	zero.Store(m_flowAlong);
	m_slowBuoyancyMul = 1.0f;
	zero.Store(m_flowAcross);
	m_buoyancyMul = 1.0f;
	zero.Store(m_longForce);
	m_cornerDragMul = 1.0f;
	zero.Store(m_longPosition);
	m_cornerDragSpeedMul = 1.0f;
	m_applyDrag = 1;
	m_dragScale = 1.0f;
	m_antiPitch = 0.0f;
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		BoatBuoyancyTestCorners& corner = m_corners[i];
		corner.m_water.Reset();
		corner.m_topDepth = 0.0f;
		zero.Store(corner.m_position);
	}
	for (unsigned int i = 0; i < 2; ++i)
	{
		zero.Store(m_lateralForces[i]);
		zero.Store(m_lateralPositions[i]);
	}
	m_submergedRatio = 0.0f;
	zero.Store(m_lateralForce);
}

void BoatBuoyancy::UpdateSetup(BoatPhysicsWaterTest* waterTest, SlSimdMath::SlSimdFloat* radii, WaterSurfaceProperties** properties)
{
	m_pWaterTest = waterTest;
	const BoatBuoyancySetup* const setup = m_pSetup;
	SlVector4 size;
	size = SlVec(setup->m_mVBuoyancyShapeMax) - SlVec(setup->m_mVBuoyancyShapeMin);
	m_volume = size.Z() * size.X() * size.Y();

	// the bottom corners, about the boat's shape offset
	const SlVec min(setup->m_mVBuoyancyShapeMin);
	const SlVec half = SlVec::Splat(0.5f) * (SlVec(setup->m_mVBuoyancyShapeMax) - min);
	const SlVec centre = min + half - SlVec(m_pBoat->m_shapeOffset);
	(SlVec(1.0f, -1.0f, 1.0f, 0.0f) * half + centre).Store(m_corners[0].m_localPosition);
	(SlVec(-1.0f, -1.0f, 1.0f, 0.0f) * half + centre).Store(m_corners[1].m_localPosition);
	(SlVec(1.0f, -1.0f, -1.0f, 0.0f) * half + centre).Store(m_corners[2].m_localPosition);
	(SlVec(-1.0f, -1.0f, -1.0f, 0.0f) * half + centre).Store(m_corners[3].m_localPosition);

	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		SlVec(_mm_set_ss(kWaterTestRadius)).Store(radii[i]);
		properties[i] = &m_corners[i].m_water;
		m_corners[i].m_water.m_noFlow = 0;
	}
}

void BoatBuoyancy::CollectWaterTests(SlSimdMath::SlVector4* positions)
{
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		BoatBuoyancyTestCorners& corner = m_corners[i];
		corner.m_water.Reset();
		const SlVec position = SlSimdMath::TransformPoint(SlVec(corner.m_localPosition), m_pBoat->m_shapeTransform);
		position.Store(corner.m_position);
		position.Store(positions[i]);
	}
}

void BoatBuoyancy::FindWaterIntersections()
{
	m_density = 0.0f;
	m_depth = 0.0f;
	const SlVec zero = SlVec::Zero();
	zero.Store(m_flowAlong);
	zero.Store(m_flowAcross);
	m_slowBuoyancyMul = 1.0f;
	m_buoyancyMul = 1.0f;
	m_cornerDragSpeedMul = 1.0f;
	m_cornerDragMul = 1.0f;

	unsigned int modified = 0;
	unsigned int inWater = 0;
	const float height = m_pSetup->m_mVBuoyancyShapeMax.Y() - m_pSetup->m_mVBuoyancyShapeMin.Y();
	const SlVec heightV(_mm_set_ss(height));
	const SlVec up = SplatX(heightV) * SlVec(m_pBoat->m_shapeTransform.row[1]);
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		BoatBuoyancyTestCorners& corner = m_corners[i];
		WaterSurfaceProperties& water = corner.m_water;
		if (water.m_found == 0)
		{
			water.Reset();
			corner.m_topDepth = 0.0f;
			zero.Store(corner.m_position);
			continue;
		}

		// the top of the box above the corner, and where the boat's up axis meets the water
		const SlVec position(corner.m_position);
		corner.m_topDepth = -Dot3(position + up - SlVec(water.m_surface), SlVec(water.m_surfaceNormal)).X();
		const SlVec boatUp(m_pBoat->m_shapeTransform.row[1]);
		const SlVec toSurface = Dot3(SlVec(water.m_surface) - position, boatUp);
		if (toSurface.X() > 0.0f)
		{
			(SplatX(Min(toSurface, heightV)) * boatUp + position).Store(water.m_surface);
		}

		m_depth = water.m_depth + m_depth;
		m_density = water.m_density + m_density;
		(SlVec(water.m_flowAlong) + SlVec(m_flowAlong)).Store(m_flowAlong);
		(SlVec(water.m_flowAcross) + SlVec(m_flowAcross)).Store(m_flowAcross);
		if (water.m_pBoatModifiers != 0)
		{
			if (modified == 0)
			{
				m_buoyancyMul = water.m_pBoatModifiers->m_mFBuoyancyMul;
				m_slowBuoyancyMul = water.m_pBoatModifiers->m_mFSlowSpeedMulUse;
				m_cornerDragMul = water.m_pBoatModifiers->m_mFWaterIntoDragMul;
				m_cornerDragSpeedMul = water.m_pBoatModifiers->m_mFWaterIntoMaxDragSpeedMul;
			}
			else
			{
				m_buoyancyMul = water.m_pBoatModifiers->m_mFBuoyancyMul + m_buoyancyMul;
				m_slowBuoyancyMul = water.m_pBoatModifiers->m_mFSlowSpeedMulUse + m_slowBuoyancyMul;
				m_cornerDragMul = water.m_pBoatModifiers->m_mFWaterIntoDragMul + m_cornerDragMul;
				m_cornerDragSpeedMul = water.m_pBoatModifiers->m_mFWaterIntoMaxDragSpeedMul + m_cornerDragSpeedMul;
			}
			++modified;
		}
		++inWater;
	}

	if (inWater != 0)
	{
		const float count = static_cast<float>(inWater);
		(SlVec(m_flowAlong) / SlVec::Splat(count)).Store(m_flowAlong);
		(SlVec(m_flowAcross) / SlVec::Splat(count)).Store(m_flowAcross);
		m_depth = m_depth / count;
		m_density = m_density / count;
	}
	if (modified != 0)
	{
		const float scale = 1.0f / static_cast<float>(modified);
		m_buoyancyMul = scale * m_buoyancyMul;
		m_cornerDragSpeedMul = m_cornerDragSpeedMul * scale;
		m_slowBuoyancyMul = m_slowBuoyancyMul * scale;
		m_cornerDragMul = scale * m_cornerDragMul;
	}
}

float BoatBuoyancy::FindSubmergedRatioFromArea(float depth0, float depth1, float depth2, float depth3)
{
	float below = 0.0f - (depth0 < 0.0f ? depth0 : 0.0f);
	float above = (depth0 > 0.0f ? depth0 : 0.0f) + 0.0f;
	below = below - (depth1 < 0.0f ? depth1 : 0.0f);
	above = (depth1 > 0.0f ? depth1 : 0.0f) + above;
	below = below - (depth2 < 0.0f ? depth2 : 0.0f);
	above = (depth2 > 0.0f ? depth2 : 0.0f) + above;
	below = below - (depth3 < 0.0f ? depth3 : 0.0f);
	above = (depth3 > 0.0f ? depth3 : 0.0f) + above;
	const float total = above + below;
	if (total > 0.0f)
	{
		return above / total;
	}
	return 0.0f;
}

void BoatBuoyancy::FindSubmergedVolume()
{
	m_submergedRatio = 0.0f;
	float above = 0.0f;
	float below = 0.0f;
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		const float bottom = m_corners[i].GetBottomDepth();
		above = (bottom > 0.0f ? bottom : 0.0f) + above;
		below = below - (bottom < 0.0f ? bottom : 0.0f);
		const float top = m_corners[i].GetTopDepth();
		above = (top > 0.0f ? top : 0.0f) + above;
		below = below - (top < 0.0f ? top : 0.0f);
	}
	if (above > 0.0f && above + below > 0.0f)
	{
		m_submergedRatio = above / (above + below);
	}
	m_submergedVolume = m_volume * m_submergedRatio;

	// each face from its corners: 0 and 1 at +z, 2 and 3 at -z, 0 and 2 at +x
	const float bottom0 = m_corners[0].GetBottomDepth();
	const float bottom1 = m_corners[1].GetBottomDepth();
	const float bottom2 = m_corners[2].GetBottomDepth();
	const float bottom3 = m_corners[3].GetBottomDepth();
	const float top0 = m_corners[0].GetTopDepth();
	const float top1 = m_corners[1].GetTopDepth();
	const float top2 = m_corners[2].GetTopDepth();
	const float top3 = m_corners[3].GetTopDepth();
	m_submergedFront = FindSubmergedRatioFromArea(bottom0, bottom1, top0, top1);
	m_submergedBack = FindSubmergedRatioFromArea(bottom2, bottom3, top2, top3);
	m_submergedRight = FindSubmergedRatioFromArea(bottom2, top2, bottom0, top0);
	m_submergedLeft = FindSubmergedRatioFromArea(bottom3, top3, bottom1, top1);
	m_submergedTop = FindSubmergedRatioFromArea(top2, top3, top0, top1);
	m_submergedBottom = FindSubmergedRatioFromArea(bottom2, bottom3, bottom0, bottom1);
}

float BoatBuoyancy::CalcDrag(float speed) const
{
	const float topSpeed = m_pBoat->m_pMotor->m_topSpeed;
	float ratio = topSpeed > 0.0f ? fabsf(speed) / topSpeed : 0.0f;
	ratio = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
	const BoatBuoyancySetup* const setup = m_pSetup;
	if (setup->m_mFDragPower < 0.0f)
	{
		ratio = 1.0f - ratio;
	}
	float drag = powf(ratio, fabsf(setup->m_mFDragPower));
	if (setup->m_mFDragPower < 0.0f)
	{
		drag = 1.0f - drag;
	}
	const float sign = speed < 0.0f ? -1.0f : 1.0f;
	return sign * drag * m_density * setup->m_mFLongitudinalDrag;
}

void BoatBuoyancy::ApplyLongDragForces()
{
	if (m_submergedVolume <= 0.0f)
	{
		SlVec::Zero().Store(m_longForce);
		return;
	}

	// between the back corners in the water (the boat's position without either)
	const BoatBuoyancyTestCorners& backRight = m_corners[2];
	const BoatBuoyancyTestCorners& backLeft = m_corners[3];
	SlVec centre;
	if (backRight.m_water.m_found != 0 && backLeft.m_water.m_found != 0)
	{
		centre = (SlVec(backRight.m_position) - SlVec(backLeft.m_position)) * SlVec(0.5f, 0.5f, 0.5f, 0.5f) + SlVec(backLeft.m_position);
	}
	else if (backRight.m_water.m_found != 0)
	{
		centre = SlVec(backRight.m_position);
	}
	else if (backLeft.m_water.m_found != 0)
	{
		centre = SlVec(backLeft.m_position);
	}
	else
	{
		centre = SlVec(m_pBoat->m_shapeTransform.row[3]);
	}
	BoatPhysics* const boat = m_pBoat;
	const SlVec offset = centre - SlVec(boat->m_shapeTransform.row[3]);
	const float antiPitch = m_pSetup->m_mFAntiPitch > m_antiPitch ? m_pSetup->m_mFAntiPitch : m_antiPitch;
	SlVector4 arm;
	arm = (SlVec(g_SlVector4_Zero) - offset) * SlVec::Splat(antiPitch) + offset;

	const SlVec forward(boat->m_waterForward);
	const SlVec velocity = Cross3(SlVec(boat->m_velocity.m_angular), SlVec(arm)) + SlVec(boat->m_velocity.m_linear) - SlVec(m_flowAcross);
	const float drag = CalcDrag(Dot3(velocity, forward).X()) * m_dragScale;
	(SplatX(SlVec(_mm_set_ss(-drag))) * forward).Store(m_longForce);
	m_longPosition = arm;
	if (m_applyDrag != 0)
	{
		boat->AddWorldForce(m_longForce, m_longPosition);
	}
	else
	{
		boat->AddWorldTorque(m_longForce, m_longPosition);
	}
}

// the depth at which the box's displaced water (at the buoyancy curve's middle multiplier) gives the
// force
float BoatBuoyancy::GetBoatDepthAtForce(float force, float density)
{
	float minMul;
	float maxMul;
	m_pSetup->m_mCBuoyancyMul.GetYLimits(minMul, maxMul);
	const float mul = (minMul + maxMul) * 0.5f;
	const BoatPhysics* const boat = m_pBoat;
	const float gravityScale = boat->m_pManager != 0 ? boat->m_pManager->m_gravityScale : 1.0f;
	const float gravity = static_cast<float>(boat->m_inverseMassScale * -9.81f * gravityScale);
	const float forcePerVolume = gravity * density * mul;
	const float volume = forcePerVolume != 0.0f ? force / forcePerVolume : 0.0f;
	SlVector4 size;
	(SlVec(m_pSetup->m_mVBuoyancyShapeMax) - SlVec(m_pSetup->m_mVBuoyancyShapeMin)).Store(size);
	const float area = size.Z() * size.X();
	return area > 0.0f ? volume / area : 0.0f;
}

// the lift at the centre of the submerged part, the drag against rising out of the water there, and
// each corner's drag moving and turning into the water
void BoatBuoyancy::ApplyBuoyancyForces()
{
	const BoatBuoyancySetup* const setup = m_pSetup;
	float buoyancyMul = setup->m_mCBuoyancyMul.GetSplineValue(m_submergedRatio);
	const unsigned int inWater = 0.0f < m_submergedVolume;
	BoatPhysics* const boat = m_pBoat;

	// less buoyancy at slow speed (as much as the water's modifiers allow)
	const float speed = Dot3(SlVec(boat->m_velocity.m_linear) - SlVec(m_flowAcross), SlVec(boat->m_waterForward)).X();
	if (setup->m_mFSpeedForSlowBuoyancyMph > speed && 0.0f < setup->m_mFSpeedForSlowBuoyancyMph)
	{
		const float slowMul = (1.0f - m_slowBuoyancyMul) + setup->m_mFSlowSpeedBuoyancyMul * m_slowBuoyancyMul;
		float ratio = speed / setup->m_mFSpeedForSlowBuoyancyMph;
		ratio = 0.0f > ratio ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
		ratio = ratio * ratio;
		buoyancyMul = ((1.0f - ratio) * slowMul + ratio) * buoyancyMul;
	}

	// the back corners against the front ones
	const float frontZ = m_corners[0].m_localPosition.Z();
	const float backToFront = frontZ != 0.0f ? fabsf(m_corners[2].m_localPosition.Z() / frontZ) : 1.0f;

	// nose up: no anti pitch while in the air (for a while after a change of state)
	m_antiPitch = 0.0f;
	if (0.0f < Dot3(SlVec(boat->m_velocity.m_angular), SlVec(boat->m_shapeTransform.row[0])).X())
	{
		const BoatInAir* const inAir = boat->m_pInAir;
		const float limit = inAir->m_state != 0 ? inAir->m_onWaterTime : inAir->m_submergedTime;
		const float time = limit > inAir->m_lastAirborneTime ? inAir->m_lastAirborneTime : limit;
		m_antiPitch = 1.0f - SlUnitRatio(time, 0.1f, g_SlSharedFloat_0_75);
	}

	if (inWater != 0)
	{
		const SlVec up = ConstantAt(boat->m_waterSurface.m_found != 0 ? static_cast<const void*>(&boat->m_waterSurface.m_usedNormal) : &SlSimdMath::cYAxis);

		// the centre of buoyancy: across each pair of opposite faces by how much of each is under
		// water (along the boat further back while the back sinks, less with the anti pitch)
		SlVector4 centre;
		centre = SlVec(g_SlVector4_Zero);
		const float frontBack = m_submergedFront + m_submergedBack;
		float along = frontBack > 0.0f ? m_submergedBack / frontBack : 0.5f;
		const float sides = (m_submergedLeft + m_submergedRight + m_submergedTop + m_submergedBottom) * 0.25f;
		float blend;
		float target;
		if (along > 0.5f)
		{
			blend = (along - 0.5f) + (along - 0.5f);
			target = 1.0f - sides * 0.5f;
		}
		else
		{
			blend = 1.0f - (along + along);
			target = sides * 0.5f;
		}
		along = blend * target + (1.0f - blend) * along;
		float z = (1.0f - along) * setup->m_mVBuoyancyShapeMax.Z() + setup->m_mVBuoyancyShapeMin.Z() * along;
		if (z < 0.0f)
		{
			z = (1.0f - m_antiPitch) * z;
		}
		centre.Z() = z;
		const float leftRight = m_submergedLeft + m_submergedRight;
		const float across = leftRight > 0.0f ? m_submergedRight / leftRight : 0.5f;
		centre.X() = (1.0f - across) * setup->m_mVBuoyancyShapeMin.X() + setup->m_mVBuoyancyShapeMax.X() * across;
		const float topBottom = m_submergedTop + m_submergedBottom;
		const float height = topBottom > 0.0f ? m_submergedTop / topBottom : 0.5f;
		centre.Y() = (1.0f - height) * setup->m_mVBuoyancyShapeMin.Y() + setup->m_mVBuoyancyShapeMax.Y() * height;

		const float density = boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_density : 1.2f;
		const float gravityScale = boat->m_pManager != 0 ? boat->m_pManager->m_gravityScale : 1.0f;
		const float gravity = static_cast<float>(boat->m_inverseMassScale * -9.81f * gravityScale);
		const SlVec c = SlVec(centre);
		SlVector4 arm;
		arm = SplatY(c) * SlVec(boat->m_shapeTransform.row[1]) + SplatX(c) * SlVec(boat->m_shapeTransform.row[0]) + SplatZ(c) * SlVec(boat->m_shapeTransform.row[2]);
		const float lift = -density * m_submergedVolume * gravity * buoyancyMul * m_buoyancyMul;
		SlVector4 force;
		force = SlVec::Splat(lift) * up;
		boat->AddWorldForce(force, arm);

		// drag against rising out of the water at the centre, no more than the lift (the rest
		// pushes along the water's normal)
		const SlVec normal = ConstantAt(boat->m_waterSurface.m_found != 0 ? static_cast<const void*>(&boat->m_waterSurface.m_surfaceNormal) : &SlSimdMath::cYAxis);
		const SlVec velocity = Cross3(SlVec(boat->m_velocity.m_angular), SlVec(arm)) + SlVec(boat->m_velocity.m_linear) - SlVec(m_flowAlong);
		float rising = Dot3(velocity, normal).X();
		if (rising > 0.0f)
		{
			if (rising > setup->m_mFMaxDragSpeedOutOfWaterCOM)
			{
				rising = setup->m_mFMaxDragSpeedOutOfWaterCOM;
			}
			float drag = -buoyancyMul * GetDragForceV(rising, m_density, setup->m_mFBuoyancyDragOutCOM);
			float excess = 0.0f;
			if (lift < drag)
			{
				excess = drag - lift;
				drag = lift;
			}
			if (drag < -lift)
			{
				excess = drag + lift;
				drag = -lift;
			}
			force = SlVec::Splat(drag) * up;
			boat->AddWorldForce(force, arm);
			SlVector4 rest;
			rest = SlVec::Splat(excess) * normal;
			boat->AddWorldForce(rest);
		}
	}

	// rolled over: more rotational drag
	const float maxAngle = static_cast<float>(setup->m_mFRotationalAngleMaxDrag * static_cast<double>(kDegreesToRadians));
	float roll = maxAngle > 0.0f ? fabsf(boat->m_waterRoll) / maxAngle : 0.0f;
	roll = roll < 0.0f ? 0.0f : (roll > 1.0f ? 1.0f : roll);
	const float rotationalDrag = setup->m_mFRotationalDragConstant * roll;

	// the corners moving into the water; the fastest one's speed limited and the rest scaled with it
	unsigned int active[kNumCorners];
	float into[kNumCorners];
	SlVector4 arms[kNumCorners];
	SlVector4 normals[kNumCorners];
	int fastest = -1;
	float fastestSpeed = 0.0f;
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		const BoatBuoyancyTestCorners& corner = m_corners[i];
		active[i] = 0;
		if (inWater != 0 && corner.m_water.m_found != 0 && 0.0f < corner.m_water.m_depth)
		{
			arms[i] = SlVec(corner.m_position) - SlVec(boat->m_shapeTransform.row[3]);
			normals[i] = SlVec(corner.m_water.m_surfaceNormal);
			const SlVec velocity = Cross3(SlVec(boat->m_velocity.m_angular), SlVec(arms[i])) + SlVec(boat->m_velocity.m_linear) - SlVec(corner.m_water.m_flowAlong);
			into[i] = Dot3(velocity, SlSimdMath::SlVec(normals[i])).X();
			active[i] = 1;
			if (fastest == -1 || into[i] < fastestSpeed)
			{
				fastest = static_cast<int>(i);
				fastestSpeed = into[i];
			}
		}
	}
	if (fastest != -1)
	{
		const float limit = -setup->m_mFMaxDragSpeedIntoWaterCorner * m_cornerDragSpeedMul;
		if (into[fastest] < limit)
		{
			const float most = into[fastest];
			for (unsigned int i = 0; i < kNumCorners; ++i)
			{
				if (active[i] != 0 && into[i] < 0.0f)
				{
					into[i] = fabsf(into[i] / most) * limit;
				}
			}
		}
	}

	const SlVec forward(boat->m_shapeTransform.row[2]);
	const SlVec boatUp(boat->m_shapeTransform.row[1]);
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		if (active[i] == 0)
		{
			continue;
		}
		const float waterDensity = m_corners[i].m_water.m_density;
		SlVec arm = SlVec(arms[i]);
		const SlVec across = arm - Dot3Splat(arm, forward) * forward;
		if (into[i] < 0.0f)
		{
			float cornerDrag = setup->m_mFBuoyancyDragInCorner;
			if (i == 2 || i == 3)
			{
				arm = arm + SlVec::Splat(m_antiPitch) * (across - arm);
			}
			else
			{
				cornerDrag = cornerDrag * backToFront;
			}
			SlVector4 force;
			force = SlVec::Splat(-buoyancyMul * GetDragForceV(into[i], waterDensity, cornerDrag * m_cornerDragMul)) * SlVec(normals[i]);
			SlVector4 at;
			at = arm;
			boat->AddWorldForce(force);
			boat->AddWorldTorque(force, at);
		}

		// the corner turning down into the water about the boat's length
		const SlVec turning = Cross3(SlVec(boat->m_velocity.m_angular), across);
		const float down = Dot3(turning - Dot3Splat(turning, forward) * forward, boatUp).X();
		if (down < 0.0f)
		{
			const float limit = -setup->m_mFRotationalDragMaxSpeed;
			const float clamped = down <= limit ? limit : down;
			SlVector4 torque;
			torque = SlVec::Splat(-buoyancyMul * GetDragForceV(clamped, waterDensity, rotationalDrag)) * boatUp;
			SlVector4 at;
			at = across;
			boat->AddWorldTorque(torque, at);
		}
	}
}

// the drag against sliding sideways: at the front and the back corner furthest towards the slide (in
// the water, along the water's surface across the boat), each corner's speed limited to the setup's
// side speed; what the limit took off acts at the centre of mass (limited too). Unless the boat is
// upside down each corner's drag also turns it, applied lifted towards the water's surface by the
// anti roll.
void BoatBuoyancy::ApplyLateralDragForces()
{
	if (m_submergedVolume <= 0.0f)
	{
		return;
	}
	const BoatBuoyancySetup* const setup = m_pSetup;
	float antiRoll = setup->m_mFAntiRoll;
	if (m_submergedRatio > 0.99f)
	{
		antiRoll = 1.0f;
	}

	// the corners (or where the water meets them) and the velocity in the boat's frame
	BoatPhysics* const boat = m_pBoat;
	SlVector4 local[kNumCorners];
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		const BoatBuoyancyTestCorners& corner = m_corners[i];
		if (corner.m_water.m_found == 0)
		{
			local[i] = SlVec(corner.m_localPosition);
		}
		else
		{
			const SlVec offset = SlVec(corner.m_water.m_surface) - SlVec(boat->m_shapeTransform.row[3]);
			local[i].X() = Dot3(offset, SlVec(boat->m_shapeTransform.row[0])).X();
			local[i].Y() = Dot3(offset, SlVec(boat->m_shapeTransform.row[1])).X();
			local[i].Z() = Dot3(offset, SlVec(boat->m_shapeTransform.row[2])).X();
			local[i].W() = corner.m_water.m_surface.W();
		}
	}
	const SlVec velocity = SlVec(boat->m_velocity.m_linear) - SlVec(m_flowAcross);
	const float slide = Dot3(velocity, SlVec(boat->m_shapeTransform.row[0])).X();

	// the front (+z) and the back corner furthest towards the slide
	int chosen[2] = { -1, -1 };
	float chosenX[2] = { 0.0f, 0.0f };
	for (unsigned int i = 0; i < kNumCorners; ++i)
	{
		const unsigned int end = local[i].Z() > 0.0f ? 0 : 1;
		const float x = local[i].X();
		if (chosen[end] == -1 || (slide > 0.0f && chosenX[end] < x) || (slide < 0.0f && x < chosenX[end]))
		{
			chosen[end] = static_cast<int>(i);
			chosenX[end] = x;
		}
	}
	if (chosen[0] == -1 || chosen[1] == -1)
	{
		return;
	}

	const float coefficient = setup->m_mCLateralDragCoeff.GetSplineValue(m_submergedRatio);
	SlVector4 directions[2];
	SlVector4 arms[2];
	float speeds[2];
	for (unsigned int end = 0; end < 2; ++end)
	{
		const BoatBuoyancyTestCorners& corner = m_corners[chosen[end]];
		if (corner.m_water.m_found == 0)
		{
			directions[end] = SlVec::Zero();
			arms[end] = SlVec::Zero();
			speeds[end] = 0.0f;
			continue;
		}
		arms[end] = SlVec(corner.m_water.m_surface) - SlVec(boat->m_shapeTransform.row[3]);
		const SlVec normal(corner.m_water.m_surfaceNormal);
		const SlVec along = Normalise3(Cross3(SlVec(boat->m_shapeTransform.row[0]), normal));
		directions[end] = Normalise3(Cross3(normal, along));
		const SlVec at = Cross3(SlVec(boat->m_velocity.m_angular), SlVec(arms[end])) + SlVec(boat->m_velocity.m_linear) - SlVec(m_flowAcross);
		speeds[end] = Dot3(at, SlSimdMath::SlVec(directions[end])).X();
		if (speeds[end] * slide < 0.0f)
		{
			speeds[end] = 0.0f;
		}
	}

	// the faster end limited to the side speed, the other scaled with it
	const unsigned int faster = fabsf(speeds[0]) <= fabsf(speeds[1]);
	const unsigned int slower = faster == 0;
	const float unlimited[2] = { speeds[0], speeds[1] };
	const float maxSide = setup->m_mFLateralDragMaxSideSpeed;
	if (maxSide < speeds[faster])
	{
		speeds[slower] = maxSide * fabsf(speeds[slower] / speeds[faster]);
		speeds[faster] = maxSide;
	}
	if (speeds[faster] < -maxSide)
	{
		speeds[slower] = -maxSide * fabsf(speeds[slower] / speeds[faster]);
		speeds[faster] = -maxSide;
	}

	// what the limit took off, at the centre of mass
	const float fasterSign = unlimited[faster] >= 0.0f ? 1.0f : -1.0f;
	const float slowerSign = unlimited[slower] >= 0.0f ? 1.0f : -1.0f;
	float excess = (fabsf(unlimited[slower]) - fabsf(speeds[slower])) * slowerSign
		+ (fabsf(unlimited[faster]) - fabsf(speeds[faster])) * fasterSign + 0.0f;
	const float maxCentre = setup->m_mFLateralDragMaxSideSpeedCOM + setup->m_mFLateralDragMaxSideSpeedCOM;
	excess = excess < -maxCentre ? -maxCentre : (maxCentre < excess ? maxCentre : excess);
	(SlVec::Splat(-GetDragForceV(excess, m_density, coefficient)) * SlVec(directions[faster])).Store(m_lateralForce);
	if (m_applyDrag != 0)
	{
		boat->AddWorldForce(m_lateralForce);
	}

	for (unsigned int end = 0; end < 2; ++end)
	{
		const BoatBuoyancyTestCorners& corner = m_corners[chosen[end]];
		if (corner.m_water.m_found == 0)
		{
			continue;
		}
		const float drag = -GetDragForceV(speeds[end], corner.m_water.m_density, coefficient);
		(SlVec::Splat(drag) * SlVec(directions[end])).Store(m_lateralForces[end]);
		if (boat->m_upsideDown != 0)
		{
			continue;
		}
		const SlVec normal(corner.m_water.m_surfaceNormal);
		const float height = Dot3(SlSimdMath::SlVec(arms[end]), normal).X();
		if (height < 0.0f && setup->m_mBNeverApplyBelowCOM != 0)
		{
			antiRoll = 1.0f;
		}
		(SlVec(arms[end]) - SlVec::Splat(height * antiRoll) * normal).Store(m_lateralPositions[end]);
		if (m_applyDrag != 0)
		{
			boat->AddWorldForce(m_lateralForces[end], m_lateralPositions[end]);
		}
		else
		{
			boat->AddWorldTorque(m_lateralForces[end], m_lateralPositions[end]);
		}
	}
}
