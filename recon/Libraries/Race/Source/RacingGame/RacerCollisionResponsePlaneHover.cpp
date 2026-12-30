#include "Libraries/Race/Source/HoverPlaneParams.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "CollisionTypes.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionResponsePlaneHover.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "RacerCollisionListener.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/RacerCollisionResponsePlane.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <float.h>
#include <intrin.h>
#include <math.h>
#include <string.h>
#include "SeCore/Common/SeTickRate.h"

// Guessed: the k* names, SlMoveTowards.

namespace
{
	// Guessed: Track, Water and Line. m_mode: the surface under the plane.
	enum
	{
		kSurface_Track = 0,
		kSurface_Water = 1,
		kSurface_Line = 2,
		kSurface_None = 3
	};
}

HoverPlaneParams g_HoverPlaneParams = { 0, 5.0f, 100.0f, 100.0f, 50.0f, 10.0f, 1.0f, 0.35f, 1.5f, 3.0f, 250.0f, 250.0f, 250.0f, 200.0f, 100.0f, 1.0f, 100.0f, 2.0f, 8.0f, 1, 1, 0x400001, 25.0f, 1.0f, 0.25f, 3.0f, 3.0f, 2.0f, 5.0f };  // 0x00B95CA0

int g_PlaneEdgeCollisionDisabled = 1;  // 0x00B8F094

void RacerCollisionResponsePlaneHover::Reset()
{
	m_timeOffTrack = 0.0f;
	m_lastUp = g_SlVector4_YAxis;
	m_pBody = 0;
	m_lastSide = g_SlVector4_Zero;
	m_hasLastSide = 0;
	m_up = m_lastUp;
	m_defaultUp = g_SlVector4_YAxis;
	m_smoothedUp = m_lastUp;
	m_height = 0.0f;
	m_surfacePoint = g_SlVector4_Zero;
	m_targetHeight = 1.0f;
	m_mode = kSurface_None;
	m_probe = m_pParams->m_rayLengthMin;
	m_pGround = 0;
	m_rayHit = 0;
	m_elevationSpeed = 0.0f;
	m_timeSinceProbe = 0.0f;
}

void RacerCollisionResponsePlaneHover::InitialiseForUse(const SlSimdMath::SlVector4& up)
{
	m_lastUp = up;
	m_up = up;
	m_smoothedUp = m_lastUp;
	m_defaultUp = m_lastUp;
	m_lastSide = g_SlVector4_Zero;
	m_hasLastSide = 0;
}

RacerPlaneUserCollision::RacerPlaneUserCollision(Racer* racer)
{
	m_pRacer = racer;
}

float RacerCollisionResponsePlaneHover::GetHeightAboveTrack(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& direction)
{
	float height = FLT_MAX;
	const SlSimdMath::SlVector4 reach = SlSimdMath::SlVec::Splat(m_probe) * SlSimdMath::SlVec(direction);
	m_rayHit = 0;
	if (m_ray.RayCast(position, reach, CollisionTypes_World, m_pBody, 0, m_pParams->m_raySplitDistance, m_pParams->m_rayCollisionMask) != 0)
	{
		if ((m_pParams->m_rayCollisionMask & RacerCollisionListener::RemoveIgnoredFlags(m_ray.m_pResults->m_material[0])) != 0)
		{
			m_rayHit = 1;
			m_pGround = m_ray.m_pResults->m_pObject;
			height = m_ray.m_pResults->m_distance * m_probe;
		}
	}
	return height;
}

void RacerCollisionResponsePlaneHover::UpdateTargetHeight()
{
	using namespace SlSimdMath;
	const SlAeroplane* const body = m_pBody;
	if (body->m_pShapeGroup != 0)
	{
		const SlAABB_CE& bounds = body->m_pShapeGroup->m_localAABB;
		const float depth = fabsf((bounds.m_centre.Y() - body->m_shapeOffset.Y()) - bounds.m_extent.Y());
		const float span = fabsf(bounds.m_extent.X());
		const float roll = fabsf(body->m_trackRoll);
		// the corner (span, depth) turned by the roll about z
		SlVector4 q;
		SlVector4 corner = SlVec(span, depth, 0.0f, 0.0f);
		_ReadWriteBarrier();
		q = QuaternionAxisAngle(SlVec(g_SlVector4_ZAxis), roll * 0.5f);
		SlVec r0, r1, r2;
		QuaternionRows(q, r0, r1, r2);
		corner = TransformNormal(SlVec(corner), SlMat(r0, r1, r2, r2));
		float height = m_pParams->m_targetHeightOffset + corner.Y();
		if (!(height > m_pParams->m_targetHeightMin))
		{
			height = m_pParams->m_targetHeightMin;
		}
		m_targetHeight = height;
	}
	else
	{
		m_targetHeight = static_cast<float>(m_pParams->m_targetHeightOffset + 0.8f);
	}
}

void RacerCollisionResponsePlaneHover::UpdateRoll(float, unsigned int enabled)
{
	using namespace SlSimdMath;
	if (enabled == 0)
	{
		m_hasLastSide = 0;
		return;
	}
	SlAeroplane* const body = m_pBody;
	const SlVec side = Normalise3(Cross3(SlVec(m_up), SlVec(body->m_shapeTransform.row[2])));
	_ReadWriteBarrier();
	if (m_hasLastSide != 0)
	{
		const SlVector4 forward = SlVec(body->m_shapeTransform.row[2]);
		const SlVec last = SlVec(m_lastSide);
		const SlVector4 square = Normalise3(last - Dot3Splat(last, SlVec(forward)) * SlVec(forward));
		const SlVec product = SlVec(square) * SlVec(side);
		const float angle = acosf(Sum3(product).X() < -1.0f ? -1.0f : (Sum3(product).X() > 1.0f ? 1.0f : Sum3(product).X()));
		const float direction = Dot3(SlVec(m_up), SlVec(square)).X() < 0.0f ? -1.0f : 1.0f;
		float over = m_height - m_targetHeight;
		if (over < 0.0f)
		{
			over = 0.0f;
		}
		const float band = m_pParams->m_maxHeightRollRatio - m_pParams->m_minHeightRollRatio;
		float fade = band == 0.0f ? 1.0f : (over - m_pParams->m_minHeightRollRatio) / band;
		if (fade < 0.0f)
		{
			fade = 0.0f;
		}
		else if (1.0f < fade)
		{
			fade = 1.0f;
		}
		const float push = -direction * m_pParams->m_rollMulPreserve * angle * (1.0f - fade);
		body->SetAngularVelocity(SlVector4(SplatX(SlVec(_mm_load_ss(&push))) * SlVec(forward) + body->m_velocity.m_angular));
	}
	m_lastSide = side;
	m_hasLastSide = 1;
}

// the plane climbs or dives with how far its nose points away from the hover up vector
void RacerCollisionResponsePlaneHover::UpdateElevation(float dt, Racer* racer, float pitchInput)
{
	if (racer == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4& up = m_mode == kSurface_None ? m_defaultUp : m_up;
	const SlSimdMath::SlVector4& nose = m_pBody->m_shapeTransform.row[2];
	float facing = -SlSimdMath::Dot3(nose, up).X();
	const float sign = facing < 0.0f ? -1.0f : 1.0f;
	if (!(facing > 0.0f))
	{
		facing = -facing;
	}
	const float target = static_cast<float>(pow(facing, m_pParams->m_elevatorPower)) * sign * m_pParams->m_elevatorMax;
	float distance = m_elevationSpeed - target;
	if (!(distance > 0.0f))
	{
		distance = -distance;
	}
	// (SeTickRate: the original's rate * dt, the same after a second at any rate)
	SlMoveTowards(&m_elevationSpeed, target, distance * SeTickRate::FractionPerSecond(SeTickRate::RatePerSecond(m_pParams->m_elevatorAccel), dt));
	if (pitchInput * m_elevationSpeed > 0.0)
	{
		float limit = pitchInput * m_pParams->m_avoidElevatorMul;
		if (m_elevationSpeed < 0.0f)
		{
			if (!(m_elevationSpeed > limit))
			{
				limit = m_elevationSpeed;
			}
		}
		else if (!(m_elevationSpeed < limit))
		{
			limit = m_elevationSpeed;
		}
		m_elevationSpeed = limit;
	}
	racer->m_stickSensitivityY = m_elevationSpeed;
}

void RacerCollisionResponsePlaneHover::ApplyForces(float dt)
{
	SlBody* const body = m_pBody;
	using namespace SlSimdMath;
	const SlVec up(m_up);
	// the force starts as the up vector and is scaled in place
	SlVector4 force = up;
	float height = Dot3(SlVec(body->m_shapeTransform.row[3]) - m_surfacePoint, up).X();
	if (!(height > 0.0f))
	{
		height = 0.0f;
	}
	m_height = height;
	const HoverPlaneParams* const params = m_pParams;
	const float target = m_targetHeight;
	const int mode = m_mode;
	const float mass = body->m_mass;
	if (!(target > height))
	{
		if (target < height)
		{
			const float ratio = SlUnitRatio(height, target, params->m_maxHeight);
			const float gain = (mode == kSurface_Track || mode == kSurface_Line) ? params->m_attractionAccelOnLand : params->m_attractionAccelOnWater;
			const float scale = -mass * gain * ratio;
			force = SlVec::Splat(scale) * SlVec(force);
			body->AddWorldForce(force);
		}
	}
	else
	{
		float damping = 0.0f;
		const float rising = Dot3(SlVec(body->m_velocity.m_linear), up).X();
		if (rising < 0.0f)
		{
			damping = -rising * params->m_antiVelocityAccel;
		}
		float lift = 0.0f;
		if (mode == kSurface_Water)
		{
			const float surfaceRising = Dot3(SlVec(m_water.m_flow), up).X();
			if (surfaceRising > 0.0f)
			{
				lift = surfaceRising * params->m_waveVelocityAccel;
			}
		}
		const float ratio = SlUnitRatio(height, 0.0f, target);
		const float scale = (params->m_repulsionAccel + damping + lift) * mass * (1.0f - ratio);
		force = SlVec::Splat(scale) * SlVec(force);
		body->AddWorldForce(force);
	}
	m_timeSinceProbe = dt + m_timeSinceProbe;
	if (m_timeSinceProbe > 1.5f)
	{
		SlMoveTowards(&m_probe, params->m_rayLengthMin, dt * params->m_rayLengthDecreaseRate);
	}
}

// The constructor: the ray ("PlaneHoverRay") has the hover ray type (0x20000) and collides with the world
// (flags 0x2), and goes in the physics manager's collision world.
RacerCollisionResponsePlaneHover::RacerCollisionResponsePlaneHover()
	: m_pParams(&g_HoverPlaneParams), m_water(0)
{
	SlCollisionRay* const ray = &m_ray;
	ray->SetName("PlaneHoverRay");
	ray->SetCollisionType(CollisionTypes_HoverRay);
	ray->SetCollisionFlags(CollisionTypes_World);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(ray);
	Reset();
}

// The plane hover response's destructor: its ray leaves the collision world.
RacerCollisionResponsePlaneHover::~RacerCollisionResponsePlaneHover()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

// The surface under the plane: probed from the setup's ray offset ahead (the nose squared to the up vector) straight
// down, against the track and the water (unless the water says to ignore it). The nearer one gives the surface normal
// and point (the track or the water; the default up is the normal when the surface says so, else the Y axis); a racer
// on a racing line has it fixed for the plane's own line tracker. With neither and the setup asking for it, a racer
// off the track edges counts the time away and is respotted after too long or too far; the line, when the tracker has
// one, gives the point the setup's offset down it and its cross section normal. Without a surface the probe grows
// towards its maximum. The up vector then turns towards the surface normal without its roll part (quickly when facing
// it or on a fast surface) and takes the roll part at the roll rate. Whether a surface was found.
unsigned int RacerCollisionResponsePlaneHover::FindCurrentSurface(float dt, Racer* racer)
{
	using namespace SlSimdMath;
	const SlAeroplane* const body = m_pBody;
	const SlVec nose(body->m_shapeTransform.row[2]);
	const SlVec up(m_up);
	const float along = Dot3(nose, up).X();
	const SlVec forward = Normalise3(nose - SlVec::Splat(-along) * up);
	SlVector4 position;
	(forward * SlVec::Splat(m_pParams->m_rayOffset) + SlVec(body->m_shapeTransform.row[3])).Store(position);
	SlVector4 down;
	(up * SlVec(g_SlVector4_NegativeOne)).Store(down);
	const float trackHeight = GetHeightAboveTrack(position, down);
	float waterHeight = FLT_MAX;
	m_water.Reset();
	SlSimdFloat probe;
	probe.m_value = _mm_set_ss(m_probe);
	if (Racer::GetWaterProperties(position, probe, m_water) != 0 && (m_water.m_flags & WaterSurfacePropertiesBase::kWaterFlag_NoHover) == 0)
	{
		waterHeight = -m_water.m_depth;
	}
	int fast = 0;
	m_mode = kSurface_None;
	if (trackHeight == FLT_MAX && waterHeight == FLT_MAX)
	{
		if (m_pParams->m_useSplineWhenNoFloor != 0 && racer != 0)
		{
			const NavRacingLineLocation* const location = &racer->m_lineTracker.m_location;
			if (location != 0)
			{
				float left;
				float right;
				location->GetDistanceFromTrackEdges(left, right, 0);
				if (left < 0.0f || right < 0.0f)
				{
					const float away = m_timeOffTrack + dt;
					m_timeOffTrack = away;
					const float off = left < right ? left : right;
					if (m_pParams->m_distOffTrackForRespot < -off || m_pParams->m_timeOffTrackForRespot < away)
					{
						racer->RequestRespot(RespotReason_OutOfBounds, eDriveMode_Any, 0xFFFFFFFF);
					}
					if (m_tracker.m_location.m_pLine != 0)
					{
						NavRacingLineTracker* const tracker = &m_tracker;
						tracker->UpdatePosition(position, 0);
						if (tracker != 0)
						{
							float distance = 0.0f;
							NavRacingLineLocation point;
							m_surfacePoint = tracker->GetPointDownRacingLine(m_pParams->m_rayOffset, &point, &distance, 0, 0);
							point.GetTrackUp(&m_smoothedUp);
							m_mode = kSurface_Line;
						}
					}
				}
			}
		}
	}
	else
	{
		m_timeOffTrack = 0.0f;
		if (waterHeight > trackHeight)
		{
			const SlCollisionRayCastResult* const result = m_ray.m_pResults;
			m_mode = kSurface_Track;
			m_smoothedUp = result->m_normal;
			m_surfacePoint = result->m_point;
			m_defaultUp = (result->m_material[0] & CollisionMaterial_HoverNormal) != 0 ? m_smoothedUp : g_SlVector4_YAxis;
			fast = (result->m_material[0] & CollisionMaterial_HoverFast) != 0;
		}
		else
		{
			m_mode = kSurface_Water;
			m_smoothedUp = m_pParams->m_useWaterQuadNormal != 0 ? m_water.m_normal : m_water.m_surfaceNormal;
			m_surfacePoint = m_water.m_surface;
			m_defaultUp = (m_water.m_flags & WaterSurfacePropertiesBase::kWaterFlag_HasNormal) != 0 ? m_smoothedUp : g_SlVector4_YAxis;
		}
		if (racer != 0)
		{
			const NavRacingLineLocation* const location = &racer->m_lineTracker.m_location;
			if (location != 0 && racer->m_lineTracker.m_location.m_pLine != 0)
			{
				m_tracker.SetFixedRacingLine(racer->m_lineTracker.m_location.m_pLine, racer->m_lineTracker.m_location.m_segment, 0);
				m_tracker.UpdatePosition(position, 0);
			}
		}
	}
	if (m_mode == kSurface_None)
	{
		const HoverPlaneParams* const params = m_pParams;
		if (m_probe < params->m_rayLengthMax)
		{
			const float step = params->m_rayLengthIncreaseRate * dt;
			SlMoveTowards(&m_probe, params->m_rayLengthMax, step);
		}
		m_timeSinceProbe = 0.0f;
	}

	const SlVec side = Normalise3(Cross3(SlVec(m_up), SlVec(m_pBody->m_shapeTransform.row[2])));
	const SlVec normal(m_smoothedUp);
	const SlVec across = Normalise3(Cross3(normal, SlVec(m_pBody->m_shapeTransform.row[2])));
	const SlVec facing = Normalise3(Cross3(across, normal));
	const SlVec roll = SlVec::Splat(Dot3(normal, side).X()) * side;
	const float facingUp = Dot3(facing, SlVec(m_up)).X();
	const SlVec pitch = normal - roll;
	float rate;
	if (0.0f < facingUp || fast != 0)
	{
		rate = 60.0f;
	}
	else
	{
		rate = m_pParams->m_pitchLerp;
	}
	// the blends are a 60 Hz step's (SeTickRate: the 60 Hz step's blend, compounded over the step's share)
	const float n = SeTickRate::N();
	const float pitchStep = dt / n * rate;
	float pitchBlend = pitchStep;
	if (0.0f > pitchStep)
	{
		pitchBlend = 0.0f;
	}
	else if (1.0f < pitchStep)
	{
		pitchBlend = 1.0f;
	}
	pitchBlend = SeTickRate::FractionToTarget(pitchBlend, n);
	(SlVec::Splat(pitchBlend) * (pitch - SlVec(m_up)) + SlVec(m_up)).Store(m_up);
	float rollRate;
	if (fast != 0)
	{
		rollRate = 15.0f;
	}
	else
	{
		rollRate = m_pParams->m_yawRollLerp;
	}
	const float rollStep = rollRate * (dt / n);
	float rollBlend = rollStep;
	if (0.0f > rollStep)
	{
		rollBlend = 0.0f;
	}
	else if (1.0f < rollStep)
	{
		rollBlend = 1.0f;
	}
	rollBlend = SeTickRate::FractionToTarget(rollBlend, n);
	(SlVec::Splat(rollBlend) * roll + SlVec(m_up)).Store(m_up);
	Normalise3(SlVec(m_up)).Store(m_up);
	return m_mode != kSurface_None;
}

// keeps a plane inside the track edges. A tracker fixed on the racer's current racing
// line follows the four bottom corners of the plane's collision body (taken through its shape transform). When a corner is beyond
// an edge, a contact against the hover ground object pushes it back along the track up (left edge) or down (right edge) by the
// overshoot. Nothing happens while the switch is on, without a racer, line, world, plane model, plane response or ground object,
// or in an All-Star drive.
void RacerPlaneUserCollision::OnUserCollision(SlAeroplane* plane)
{
	using namespace SlSimdMath;
	if (g_PlaneEdgeCollisionDisabled == 0 && m_pRacer != 0 && m_pRacer->GetAllStarDriveMode() == eDriveMode_Car &&
		&m_pRacer->m_lineTracker != 0 &&
		m_pRacer->m_lineTracker.m_location.m_pLine != 0 && plane->m_pWorld != 0 && m_pRacer->GetVehicleModel(eVehicleType_Plane) != 0)
	{
		RacerCollisionResponsePlane* const response = m_pRacer->GetVehicleModel(eVehicleType_Plane)->m_pListener->GetPlaneResponse();
		const RacerCollisionResponsePlaneHover* const hover = response != 0 ? &response->m_hover : 0;
		if (hover != 0)
		{
			SlCollisionObject* const ground = hover->m_pGround;
			if (ground != 0)
			{
				NavRacingLineTracker tracker;
				tracker.SetFixedRacingLine(m_pRacer->m_lineTracker.m_location.m_pLine, m_pRacer->m_lineTracker.m_location.m_segment, 0);
				const SlVector4& bodyMin = plane->m_setup.m_general.m_collisionBodyMin;
				const SlVector4& bodyMax = plane->m_setup.m_general.m_collisionBodyMax;
				SlVector4 corners[4];
				SlVec(bodyMin.X(), bodyMin.Y(), bodyMin.Z(), 0.0f).Store(corners[0]);
				SlVec(bodyMax.X(), bodyMin.Y(), bodyMin.Z(), 0.0f).Store(corners[1]);
				SlVec(bodyMax.X(), bodyMin.Y(), bodyMax.Z(), 0.0f).Store(corners[2]);
				SlVec(bodyMin.X(), bodyMin.Y(), bodyMax.Z(), 0.0f).Store(corners[3]);
				for (int i = 0; i < 4; ++i)
				{
					SlVector4& corner = corners[i];
					TransformPoint(SlVec(corner), SlMat(plane->m_shapeTransform)).Store(corner);
					tracker.UpdatePosition(corner, 0);
					float left = 0.0f;
					float right = 0.0f;
					if (tracker.m_location.GetDistanceFromTrackEdges(left, right, 0) && (left < 0.0f || right < 0.0f))
					{
						SlVector4 up;
						SlVector4 side;
						SlVector4 dir;
						tracker.m_location.GetTrackSide(&up);
						tracker.m_location.GetTrackUp(&side);
						tracker.m_location.GetTrackDir(&dir);
						float depth = -right;
						if (left < 0.0f)
						{
							(SlVec(up) * SlVec(-1.0f, -1.0f, -1.0f, -1.0f)).Store(up);
							depth = -left;
						}
						SlCollisionResultInfo info;
						info.m_pObjectA = plane;
						info.m_pObjectB = ground;
						info.m_pShapeA = plane->m_pShape;
						info.m_pShapeB = ground->m_pShape;
						SlCollisionResult* const result = plane->m_pWorld->m_pResultPairManager->AddResult(info);
						SlCollisionPointContact contact;
						const SlVec point(corner);
						const SlVec normal(up);
						contact.m_material[3] = 0;
						contact.m_material[1] = 0;
						contact.m_onTriangle = 0;
						contact.m_material[0] = 0x200000;
						point.Store(contact.m_pointA);
						contact.m_depth = depth;
						(SlVec::Splat(depth) * normal + point).Store(contact.m_pointB);
						(SlVec(side) + point).Store(contact.m_triangle[1]);
						(SlVec(dir) + point).Store(contact.m_triangle[2]);
						normal.Store(contact.m_normal);
						point.Store(contact.m_triangle[0]);
						contact.m_onTriangle = 1;
						SlCollisionPoint* const added = result->AddNewPoint(ground, contact);
						if (added != 0)
						{
							added->m_userTag = plane;
							added->m_restitution = 0.0f;
							added->m_friction = 0.0f;
							added->m_debugColour = SlColourStatic<SlColourRGBA>::BLUE.m_packed;
							added->m_impulseScale[3] = 0.0f;
							added->m_invalid = 1;
							added->m_impulseScale[2] = 0.0f;
						}
					}
				}
			}
		}
	}
}

void RacerCollisionResponsePlaneHover::Update(float dt, SlAeroplane* plane, float pitchInput)
{
	m_pBody = plane;
	if (plane == 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(plane);
	if (racer == 0 || racer->GetDriveMode(1) == eDriveMode_Plane)
	{
		return;
	}
	UpdateTargetHeight();
	const unsigned int surface = FindCurrentSurface(dt, racer);
	if (surface != 0)
	{
		ApplyForces(dt);
	}
	RacerHoverPlaneUpListener* const listener = racer->m_pHoverPlaneUpListener;
	if (listener != 0)
	{
		listener->m_up = m_up;
	}
	UpdateRoll(dt, surface);
	UpdateElevation(dt, racer, pitchInput);
	m_lastUp = m_up;
}
