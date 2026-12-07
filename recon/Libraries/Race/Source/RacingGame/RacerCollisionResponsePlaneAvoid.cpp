#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "RacerCollisionResponsePlaneAvoid.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "RacerParamsClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <new>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_PlaneAvoid_RayStep = 20.0f;                                          // 0x00BB4884 (20)
float g_PlaneAvoid_Cooldown = 0.05f;                                         // 0x00BB4944 (0.05)

namespace
{
	const float g_PlaneAvoid_RatioLow = 0.707f;
}

void RacerCollisionResponsePlaneAvoid::Reset()
{
	m_avoiding = 0;
	m_cooldown = 0.0f;
	m_avoidSteer = 0.0f;
	m_avoidPitch = 0.0f;
	m_steerInput = 0.0f;
	m_pitchInput = 0.0f;
}

// out of the collision world, then the phantom and the ray go with their members
RacerCollisionResponsePlaneAvoid::~RacerCollisionResponsePlaneAvoid()
{
	m_pBody = 0;
	m_pSphere = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_phantom);
}

// The avoidance for a frame: a ray along the plane's flight path (its look-ahead time at its
// speed) finds what is ahead; the angle the plane meets it at sets how hard to steer and pitch away
// (towards the side and up the surface faces), then the plane's inputs ease towards that. The
// sphere phantom around the plane pushes it off what it touches (OnAddPoint). All-star planes in
// their own drive mode avoid only their kind of surface (mask 1) and keep their inputs.
void RacerCollisionResponsePlaneAvoid::Update(float dt, SlBody* body)
{
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	m_pBody = body;
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
	if (racer == 0 || body == 0)
	{
		return;
	}
	m_avoiding = 0;
	racer->m_stickSensitivityX = 0.0f;
	racer->m_stickSensitivityY = 0.0f;
	if (params->m_collision.m_planeAvoid.m_enable == 0)
	{
		m_cooldown = 0.0f;
		m_avoiding = 0;
		m_avoidSteer = 0.0f;
		m_avoidPitch = 0.0f;
		m_steerInput = 0.0f;
		m_pitchInput = 0.0f;
		return;
	}
	const int control = racer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}
	const SlAeroplane* const plane = static_cast<const SlAeroplane*>(body);
	const float speed = plane->m_speed;
	if (plane->m_setup.m_main.m_minSpeed > speed)
	{
		return;
	}
	m_materialMask = 0;
	int allStarMode = 0;
	if ((static_cast<unsigned char>(racer->m_statusController.m_activeStatusMask) & ::status_AllStar) != 0 &&
		racer->GetAllStarDriveMode() != ::eDriveMode_Plane)
	{
		allStarMode = 1;
		m_materialMask = 1;
	}
	else
	{
		m_materialMask = 0x10000;
	}
	if ((RacerCollisionListener::GetVehicleInterestedCollisionMaterials(racer) & m_materialMask) == 0)
	{
		return;
	}
	float steerTarget = m_cooldown - dt;          // the PC keeps this value as the target when nothing changes it
	float pitchTarget = 0.0f;
	m_cooldown = steerTarget;
	if (steerTarget < 0.0f)
	{
		m_cooldown = 0.0f;
		m_avoidSteer = 0.0f;
		m_avoidPitch = 0.0f;
	}

	const SlSimdMath::SlMatrix4& transform = body->m_shapeTransform;
	const float lookAhead = params->m_collision.m_planeAvoid.m_lookaheadTimeToAvoid * speed;
	using SlSimdMath::SlVec;
	SlSimdMath::SlVector4 ray;
	(SlVec(transform.row[2]) * lookAhead).Store(ray);
	if (m_ray.RayCast(transform.row[3], ray, CollisionTypes_World, body, 0, g_PlaneAvoid_RayStep, m_materialMask) != 0)
	{
		const SlVec normal(m_ray.m_pResults[0].m_normal);
		const SlSimdMath::SlVector4& groundUp = static_cast<const SlAeroplane*>(body)->m_trackFrame.row[1];
		const float facing = fabsf(SlSimdMath::Dot3(SlVec(groundUp), normal).X());
		const float sideDot = SlSimdMath::Dot3(SlVec(transform.row[0]), normal).X();
		const float sideRatio = SlUnitRatio(1.0f - facing, g_PlaneAvoid_RatioLow, 1.0f);
		const float side = sideDot < 0.0f ? -1.0f : 1.0f;
		m_avoidSteer = side * sideRatio;
		const float upDot = SlSimdMath::Dot3(SlVec(transform.row[1]), normal).X();
		const float upRatio = SlUnitRatio(facing, g_PlaneAvoid_RatioLow, 1.0f);
		const float up = upDot < 0.0f ? -1.0f : 1.0f;
		pitchTarget = up * upRatio;
		m_avoidPitch = pitchTarget;
		if (allStarMode == 0)
		{
			// how squarely the flight path (flattened onto the ground) meets the surface
			const SlVec ground(groundUp);
			const SlVec heading(transform.row[2]);
			const SlVec forward = SlSimdMath::Normalise3(heading - SlSimdMath::Dot3Splat(ground, heading) * ground);
			const SlVec across = normal - SlSimdMath::Dot3Splat(ground, normal) * ground;
			// how hard to avoid a surface met at the angle whose sine is the sum of the product given: none at a
			// glancing angle, full head on (1 - (1 - degrees / 90) ^ power, times the strength). The clamp evaluates
			// its argument at each use.
			{
				const SlVec product = across * forward;
				const float clamped = fabsf(SlSimdMath::Sum3(product).X()) < 0.0f ? 0.0f : (fabsf(SlSimdMath::Sum3(product).X()) > 1.0f ? 1.0f : fabsf(SlSimdMath::Sum3(product).X()));
				const float radians = asinf(clamped);
				const float degrees = static_cast<float>(radians * static_cast<double>(kRadiansToDegrees));
				const float quarter = degrees / 90.0f;
				const float square = 1.0f - quarter;
				steerTarget = (1.0f - powf(square, params->m_collision.m_planeAvoid.m_steerPowerForAngle)) * params->m_collision.m_planeAvoid.m_maxSteerAmount * m_avoidSteer;
			}
		}
		const SlVec ground(groundUp);
		// the same strength for the pitch
		{
			const SlVec product = (SlSimdMath::Dot3Splat(ground, normal) * ground) * SlVec(transform.row[2]);
			const float clamped = fabsf(SlSimdMath::Sum3(product).X()) < 0.0f ? 0.0f : (fabsf(SlSimdMath::Sum3(product).X()) > 1.0f ? 1.0f : fabsf(SlSimdMath::Sum3(product).X()));
			const float radians = asinf(clamped);
			const float degrees = static_cast<float>(radians * static_cast<double>(kRadiansToDegrees));
			const float quarter = degrees / 90.0f;
			const float square = 1.0f - quarter;
			pitchTarget = (1.0f - powf(square, params->m_collision.m_planeAvoid.m_steerPowerForAngle)) * params->m_collision.m_planeAvoid.m_maxSteerAmount * pitchTarget;
		}
		m_avoiding = 1;
		m_cooldown = g_PlaneAvoid_Cooldown;
	}
	if ((static_cast<unsigned char>(racer->m_statusController.m_activeStatusMask) & ::status_AllStar) != 0 &&
		racer->GetAllStarDriveMode() != ::eDriveMode_Plane)
	{
		allStarMode = 1;
	}
	else
	{
		m_materialMask = 0x10000;
		m_pSphere->m_radius = params->m_collision.m_planeAvoid.m_maxSphereSize;
		m_phantom.SetWorldTransform(m_pBody->m_shapeTransform);
		allStarMode = 0;
		m_phantom.InternalCheckPairs(1);
	}
	SlMoveTowards(&m_steerInput, steerTarget, fabsf(steerTarget - m_steerInput) * params->m_collision.m_planeAvoid.m_steerAccelRate * dt);
	SlMoveTowards(&m_pitchInput, pitchTarget, fabsf(pitchTarget - m_pitchInput) * params->m_collision.m_planeAvoid.m_steerAccelRate * dt);
	if (racer->GetTransformState() == 1 && allStarMode == 0)
	{
		racer->m_stickSensitivityX = m_steerInput;
		racer->m_stickSensitivityY = m_pitchInput;
	}
	m_pBody = 0;
}

void RacerCollisionResponsePlaneAvoid::OnAddPoint(SlCollisionPoint* point)
{
	if ((m_materialMask & point->m_material[0]) == 0)
	{
		return;
	}
	// the point's normal (flipped when the body is the point's second object) pushes the body away by
	// its mass times the push faded out over the avoidance range, plus a damping of its speed into the normal
	using namespace SlSimdMath;
	SlBody* const body = m_pBody;
	SlVector4 normal = SlVec(point->m_normal);
	if (body == point->m_pObjectB)
	{
		normal = SlVec(-1.0f, -1.0f, -1.0f, -1.0f) * SlVec(normal);
	}
	const RacerParamsCollision::AvoidParams& params = GameDatabase::m_pRacerParams->m_collision.m_planeAvoid;
	const float ratio = SlUnitRatio(params.m_maxSphereSize - fabsf(point->m_depth), params.m_minSphereSize, params.m_maxSphereSize);
	const float fade = 1.0f - ratio;
	const float closing = Dot3(SlVec(body->m_velocity.m_linear), SlVec(normal)).X();
	float damping = 0.0f;
	if (closing < 0.0f)
	{
		damping = fade * -closing * params.m_velocityAccel;
	}
	const float scale = (fade * params.m_penetrationAccel + damping) * body->m_mass;
	const SlVector4 force = SlVec::Splat(scale) * SlVec(normal);
	body->AddWorldForce(force);
}

// The constructor: the look-ahead ray (5 results, "PlaneAvoidRay") and the sphere phantom ("PlaneAvoidPhantom", its debug
// colour), both colliding with collision type 2 against flags 0x10000 and in the physics manager's collision world.
RacerCollisionResponsePlaneAvoid::RacerCollisionResponsePlaneAvoid()
{
	m_ray.SetName("PlaneAvoidRay");
	m_ray.SetCollisionType(CollisionTypes_AvoidRay);
	m_ray.SetCollisionFlags(CollisionTypes_World);
	m_ray.SetResultPointers(m_rayResults, 5);
	m_pSphere = new (0x10) SlCollShapeSphere();
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::BLUE.m_packed;
	m_phantom.SetName("PlaneAvoidPhantom");
	m_phantom.SetShape(m_pSphere);
	m_phantom.SetCollisionListener(this);
	m_phantom.SetCollisionType(CollisionTypes_AvoidRay);
	m_phantom.SetCollisionFlags(CollisionTypes_World);
	m_phantom.m_pShape->SetAllShapesCollisionType(CollisionTypes_AvoidRay);
	m_phantom.m_pShape->m_collisionFlags = CollisionTypes_World;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_phantom);
	m_cooldown = 0.0f;
	m_avoiding = 0;
	m_avoidSteer = 0.0f;
	m_avoidPitch = 0.0f;
	m_steerInput = 0.0f;
	m_pitchInput = 0.0f;
}
